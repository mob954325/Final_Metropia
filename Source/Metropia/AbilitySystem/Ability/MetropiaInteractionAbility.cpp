/*
* [261105] 월드 상호작용 성공 시 대상 ID와 실행 직전 활성 퀘스트를 전달하여 완료 판정
* @date 2026-11-05
* [261006] 요리 월드 상호작용 성공 시 SFX_Cook_Throw 재생
* @date 2026-10-06
* [261002] 아이콘과 같은 대상 선택을 사용하며 선택된 대상에만 F 입력 실행
* @date 2026-10-02
*/

/**
 * @brief : Ability에서 상호작용 기능을 하는 UMetropiaInteractionAbility 클래스입니다
 * @details :
 *				- 이후에 줍기가 필요하면 UMetropiaInteractionAbility 를 상속받아 UMetropiaPickupAbility 를 만들거나
 *				- 이후에 대화하기가 필요하면 UMetropiaInteractionAbility 를 상속받아 UMetropiaTalkAbility를 만들면 됩니다
 * @authors : 이창진
*/

#include "MetropiaInteractionAbility.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Interface/MetropiaInteractableInterface.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/Components/Character/MetropiaRoutingRangeComponent.h"
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"
#include "Metropia/GameInstance/MetropiaQuestFunctionLibrary.h"
#include "Metropia/Quest/MetropiaQuestSubsystem.h"

UMetropiaInteractionAbility::UMetropiaInteractionAbility()
{
	/**
	 * @brief : 상호작용 Ability의 기본 실행 정책과 상태 태그를 설정합니다
	 * @details :
	 *				- 캐릭터마다 독립 인스턴스로 실행되게 하고
	 *				- 로컬 예측이 가능하도록 설정하며
	 *				- 상호작용 중에는 Rolling 과 자기 자신 State.Interaction 을 막도록 구성합니다
	*/
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	ActivationOwnedTags.AddTag(GameplayTags.State_Interaction);
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
	ActivationBlockedTags.AddTag(GameplayTags.State_Interaction);
}

/**
 * @brief 상호작용 Ability를 활성화한다.
 * @details
 * 		- CommitAbility가 실패하면 Ability를 즉시 종료한다.
 * 		- 코스트, 쿨다운 등 시작 조건을 통과하지 못했을 때 몽타주만 재생되는 상황을 막는다.
 * 		- AvatarActor가 없거나 UMetropiaInteractableInterface를 구현하지 않았으면 Ability를 종료한다.
 * 		- 특정 클래스 Cast가 아니라 Implements를 사용해 인터페이스 구현 여부만 확인한다.
 * 		- 이는 특정 캐릭터 클래스에 의존하지 않고, 인터페이스만 구현하면 동작하게 하기 위함이다.
 * 		- 별도 InteractTag가 없으면 기본 시작 몽타주 태그를 사용한다.
 * 		- Start / Loop / End 몽타주를 같은 방식으로 태그 기반 조회할 수 있다.
 */

void UMetropiaInteractionAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                               const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                               const FGameplayEventData* TriggerEventData)
{
	// Ability 시작 조건을 통과하지 못하면 즉시 종료한다.
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	
	// 상호작용 가능한 월드 오브젝트(미믹상자 등)에게 F키 입력을 알린다. (260714 : 이성호 )
	if (!TryNotifyNearbyWorldInteractable(AvatarActor))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return; 
	}

	if (Cast<AMeropiaCookingLevelCharacter>(AvatarActor))
	{
		// 요리 상호작용은 월드 처리 후 즉시 종료하여 상태 태그가 남지 않게 한다.
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	// 상호작용 인터페이스를 구현한 Actor인지 확인한다.
	if (!AvatarActor || !AvatarActor->Implements<UMetropiaInteractableInterface>())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	CancelAimingAbility(AvatarActor);	
	
	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	bWantsToPlayEndMontage = false;

	// 지정된 태그가 없으면 기본 시작 몽타주 태그를 사용한다.
	const FGameplayTag MontageTag = InteractTag.IsValid() ? InteractTag : GameplayTags.Montage_Interaction_Start;
	PlayInteractionMontage(MontageTag);
}

/**
 * @brief 아이콘과 같은 선택 함수로 가장 가까운 월드 상호작용 대상 하나에 알립니다.
 * @details 미믹상자처럼 F키로 깨어나야 하는 월드 오브젝트를 위해 존재합니다.
 *			플레이어 자신의 상호작용 몽타주 흐름과는 독립적으로 항상 시도합니다.
 *			[260715] UMetropiaRoutingRangeComponent의 RoutingRange 값을 참조해서 찾도록 수정
 */
bool UMetropiaInteractionAbility::TryNotifyNearbyWorldInteractable(AActor* AvatarActor) const
{
	if (!IsValid(AvatarActor))
	{
		return false;
	}

	const UMetropiaRoutingRangeComponent* RoutingRangeComponent =
		AvatarActor->FindComponentByClass<UMetropiaRoutingRangeComponent>();
	if (!IsValid(RoutingRangeComponent))
	{
		UE_LOG(LogTemp, Error,
			TEXT("UMetropiaInteractionAbility::TryNotifyNearbyWorldInteractable : No UMetropiaRoutingRangeComponent found"));
		return false;
	}

	// 강조된 대상과 실행 대상을 일치시킨다. 거절하면 다른 물체로 입력을 넘기지 않는다.
	AActor* Target = RoutingRangeComponent->FindWorldInteractionTarget();
	if (!IsValid(Target))
	{
		return false;
	}
	// 실행 중 대상이 파괴되거나 퀘스트가 전환될 수 있으므로 ID와 활성 목록을 먼저 보관한다.
	const UQuestInteractionComponent* QuestInteraction = Target->FindComponentByClass<UQuestInteractionComponent>();
	const FName InteractionId = IsValid(QuestInteraction) ? QuestInteraction->GetInteractionId() : NAME_None;
	UMetropiaQuestSubsystem* QuestSubsystem = UMetropiaQuestFunctionLibrary::GetMetropiaQuestSubsystem(AvatarActor);
	const TArray<FMetropiaActiveQuest> EligibleQuests = IsValid(QuestSubsystem) && !InteractionId.IsNone()
		? QuestSubsystem->GetActiveQuests() : TArray<FMetropiaActiveQuest>();
	if (!IMetropiaWorldInteractableInterface::Execute_TryWorldInteract(Target, AvatarActor))
	{
		return false;
	}
	if (IsValid(QuestSubsystem) && !InteractionId.IsNone())
	{
		QuestSubsystem->NotifyQuestInteractionSucceeded(InteractionId, EligibleQuests);
	}
	return true;
}

/**
* @brief : 몽타주 종료 관련 모든 경우를 같은 콜백으로 묶습니다
* @details : 정상 종료든 취소든 상관없이 현재 단계의 상호작용 Ability는 여기서 닫히게 됩니다
*/
void UMetropiaInteractionAbility::PlayInteractionMontage(const FGameplayTag& MontageTag)
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	const FInteractionMontageContainer MontageTagContainer =
		IMetropiaInteractableInterface::Execute_GetInteractionMontageByTag(AvatarActor, MontageTag);
	if (!MontageTagContainer.Montage)
	{
		UE_LOG(LogGameplayTags, Warning, TEXT("UMetropiaInteractionAbility: Montage not found for tag [%s]"), *MontageTag.ToString());
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	if (MontageTag.MatchesTagExact(GameplayTags.Montage_Interaction_Start))
	{
		CurrentMontagePhase = EInteractionMontagePhase::Start;
	}
	else if (MontageTag.MatchesTagExact(GameplayTags.Montage_Interaction_Loop))
	{
		CurrentMontagePhase = EInteractionMontagePhase::Loop;
	}
	else if (MontageTag.MatchesTagExact(GameplayTags.Montage_Interaction_End))
	{
		CurrentMontagePhase = EInteractionMontagePhase::End;
	}
	else
	{
		CurrentMontagePhase = EInteractionMontagePhase::None;
	}

	ActiveMontageTask =
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, MontageTagContainer.Montage);
	if (!ActiveMontageTask)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	ActiveMontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnInteractionFinished);
	ActiveMontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnInteractionFinished);
	ActiveMontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnInteractionFinished);
	ActiveMontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnInteractionFinished);
	ActiveMontageTask->ReadyForActivation();
}

/**
	 * @brief : 현재 단계에서는 부모 정리 흐름만 사용합니다
	 * @details :
	 *	TODO 이후 상호작용 전용 정리가 필요해질 때 가장 먼저 확장할 함수
*/
void UMetropiaInteractionAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	ActiveMontageTask = nullptr;
	CurrentMontagePhase = EInteractionMontagePhase::None;
	bWantsToPlayEndMontage = false;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMetropiaInteractionAbility::InputReleased(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	Super::InputReleased(Handle, ActorInfo, ActivationInfo);

	bWantsToPlayEndMontage = true;
	if (CurrentMontagePhase == EInteractionMontagePhase::Loop)
	{
		MontageStop();
	}
}

/**
 * @brief 에이밍 어빌리티 취소하는 함수
 * @param Avatar 실행자
 */
void UMetropiaInteractionAbility::CancelAimingAbility(AActor* Avatar)
{
	UMetropiaAbilitySystemComponent* ASC = Avatar->GetComponentByClass<UMetropiaAbilitySystemComponent>();
	if (ASC)
	{
		ASC->TryCancelAbilityByInputTag(CancelInputAbility);
	}
}

/**
	 * @brief : 몽타주 종료 이벤트를 받은 뒤 실제 Ability 종료를 수행합니다
	 * @details : Ability가 아직 활성 상태일 때만 EndAbility를 호출해서 중복 종료를 피합니다
*/

void UMetropiaInteractionAbility::OnInteractionFinished()
{
	if (!IsActive())
	{
		return;
	}

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	if (!InteractTag.IsValid() && CurrentMontagePhase == EInteractionMontagePhase::Start)
	{
		const FGameplayTag NextMontageTag = bWantsToPlayEndMontage
			? GameplayTags.Montage_Interaction_End
			: GameplayTags.Montage_Interaction_Loop;
		PlayInteractionMontage(NextMontageTag);
		return;
	}

	if (!InteractTag.IsValid() && CurrentMontagePhase == EInteractionMontagePhase::Loop && bWantsToPlayEndMontage)
	{
		PlayInteractionMontage(GameplayTags.Montage_Interaction_End);
		return;
	}

	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}
