
#include "Metropia/Components/BattleBoard/MetropiaBattleBoardRuleComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "GameplayEffect.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardPlatformActor.h"
#include "Metropia/Components/BattleBoard/MetropiaBoardGraphComponent.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"

UMetropiaBoardRuleComponent::UMetropiaBoardRuleComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaBoardRuleComponent::BeginPlay()
{
	Super::BeginPlay();
	
	UWorld* world = GetWorld();
	if (!world)
	{
		return;
	}
	
	AMetropiaDungeonGameState* gameState = Cast<AMetropiaDungeonGameState>(world->GetGameState());
	if (gameState)
	{
		gameState->OnPostChangeBoardRoundDelegate.AddDynamic(this, &UMetropiaBoardRuleComponent::PlatformDamageEventWrapper);
	}
}

void UMetropiaBoardRuleComponent::PlatformDamageEventWrapper(int32 _)
{
	RemoveMagneticDamageToAllPlayer();
	SetMagneticDamageToAllPlayer();
}

/**
 * @brief 플랫폼 엑터의 상태를 설정하는 함수
 * @authors 이성호
 * @param GraphComponent 플랫폼 목록을 가진 그래프 컴포넌트
 * @param LineType 해당 플랫폼의 linetype
 * @param AreaName 플랫폼 이름
 * @param State 설정할 플래그
 * @param bEnabled 추가할건지 제거할건지
 */
void UMetropiaBoardRuleComponent::SetPlatformState(
	UMetropiaBoardGraphComponent* GraphComponent,
	EStationLineType LineType,
	FName AreaName,
	EPlatformStateType State,
	bool bEnabled)
{
	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBoardRuleComponent::SetPlatformState GraphComponent is nullptr"));
		return;
	}

	AMetropiaBattleBoardPlatformActor* Platform = GraphComponent->FindPlatform(LineType, AreaName);
	if (!IsValid(Platform))
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBoardRuleComponent::SetPlatformState platform is not found"));
		return;
	}

	Platform->SetPlatformStateFlag(State, bEnabled);
}

/**
 * @brief 탈출 가능성이 있는 노드 중 Num값 만큼 활성화하는 함수
 * @authors 이성호
 * @param GraphComponent 플랫폼 목록을 가진 그래프 컴포넌트
 * @param Num 활성화할 노드 개수
 * @details EBoardNodeType가 EBN_Escape인 노드 중 Num값 만큼 bIsEscapable 값을 true로 변경하는 함수
 */
void UMetropiaBoardRuleComponent::ActiveEscapeNodes(
	UMetropiaBoardGraphComponent* GraphComponent,
	int32 Num)
{
	if (Num <= 0)
	{
		return;
	}

	if (!GraphComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBoardRuleComponent::ActiveEscapeNodes GraphComponent is nullptr"));
		return;
	}

	TArray<AMetropiaBattleBoardPlatformActor*> CandidatePlatforms; // 후보군
	const TMap<EStationLineType, FStationPlatformArray>& PlatformMap = GraphComponent->GetPlatformMap();

	for (const TPair<EStationLineType, FStationPlatformArray>& Pair : PlatformMap)
	{
		const FStationPlatformArray& PlatformArray = Pair.Value;

		for (const TObjectPtr<AMetropiaBattleBoardPlatformActor>& Platform : PlatformArray.Platforms)
		{
			if (!IsValid(Platform))
			{
				continue;
			}

			if (Platform->GetNodeType() != EBoardNodeType::EBN_Escape)
			{
				continue;
			}

			// 이미 Escape 활성화 상태라면 제외
			if (Platform->IsActiveEscapable())
			{
				continue;
			}

			CandidatePlatforms.Add(Platform.Get());
		}
	}

	if (CandidatePlatforms.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBoardRuleComponent::ActiveEscapeNodes : No inactive escape platforms found."));
		return;
	}

	// Fisher-Yates shuffle
	for (int32 Index = CandidatePlatforms.Num() - 1; Index > 0; --Index)
	{
		const int32 SwapIndex = FMath::RandRange(0, Index);
		CandidatePlatforms.Swap(Index, SwapIndex);
	}

	const int32 ActivateCount = FMath::Min(Num, CandidatePlatforms.Num());

	for (int32 Index = 0; Index < ActivateCount; ++Index)
	{
		AMetropiaBattleBoardPlatformActor* Platform = CandidatePlatforms[Index];

		Platform->SetActiveEscape(true);

		UE_LOG(LogTemp, Display, TEXT("UMetropiaBoardRuleComponent::ActiveEscapeNodes : %d/%d selected as escape node. NodeName : %s"),
			Index + 1,
			ActivateCount,
			*Platform->GetNodeData().AreaName);
	}

	if (ActivateCount < Num)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBoardRuleComponent::ActiveEscapeNodes : Requested %d escape nodes, but only %d candidates were available."),
			Num,
			ActivateCount);
	}
}

/**
 * @brief GameState로 playerState를 찾아서 GE를 적용시키는 함수
 * @authors 이성호
 * @details playerArray로 모든 playerState에 접근해 ASC에 해당 GE가 적용되어 있는지 확인하고 
 *			적용되어 있으면 제거 후 GE를 적용한다.
 */
void UMetropiaBoardRuleComponent::SetMagneticDamageToAllPlayer()
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardRuleComponent::SetMagneticDamageToAllPlayer owner is nullptr"));
		return;
	}
	
	if (!OwnerActor->HasAuthority())
	{
		return;
	}

	if (!MagneticDamageEffectClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBattleBoardRuleComponent::SetMagneticDamageToAllPlayer MagneticDamageEffectClass is nullptr"));
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardRuleComponent::SetMagneticDamageToAllPlayer World is nullptr"));
		return;
	}

	AGameStateBase* GameState = World->GetGameState();
	if (!GameState)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardRuleComponent::SetMagneticDamageToAllPlayer GameState is nullptr"));
		return;
	}

	// 플레이어에게 GE 적용하기
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (!IsValid(PlayerState))
		{
			UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardRuleComponent::SetMagneticDamageToAllPlayer PlayerState is nullptr"));
			continue;
		}
		
		AMetropiaDungeonPlayerState* dungeonPS = Cast<AMetropiaDungeonPlayerState>(PlayerState);
		if (!dungeonPS)
		{
			UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardRuleComponent::SetMagneticDamageToAllPlayer dungeon player state is nullptr"));
			continue;
		}
		
		// 먼저 해당 엑터가 있는 맵이 자기장 상태를 가지고 있는지 확인
		if (!IsPlayerPlatformHasState(dungeonPS, EPlatformStateType::Magnetic))
		{
			UE_LOG(LogTemp, Display, TEXT("UMetropiaBattleBoardRuleComponent::SetMagneticDamageToAllPlayer %s's platform is not magnetic state"),
				*PlayerState->GetPlayerName());
			continue;
		}

		AActor* Pawn = PlayerState->GetPawn();
		if (!IsValid(Pawn))
		{
			UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardRuleComponent::SetMagneticDamageToAllPlayer Pawn is nullptr"));
			continue;
		}

		UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Pawn);
		if (!IsValid(AbilitySystemComponent))
		{
			UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardRuleComponent::SetMagneticDamageToAllPlayer AbilitySystemComponent is nullptr"));
			continue;
		}

		const TWeakObjectPtr<UAbilitySystemComponent> AbilitySystemComponentKey = AbilitySystemComponent;
		if (FActiveGameplayEffectHandle* ExistingEffectHandle = MagneticDamageEffectHandles.Find(AbilitySystemComponentKey))
		{
			if (ExistingEffectHandle->IsValid())
			{
				AbilitySystemComponent->RemoveActiveGameplayEffect(*ExistingEffectHandle);
			}

			MagneticDamageEffectHandles.Remove(AbilitySystemComponentKey);
		}

		FGameplayEffectContextHandle ContextHandle = AbilitySystemComponent->MakeEffectContext();
		ContextHandle.AddSourceObject(this);

		const FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(MagneticDamageEffectClass, 1.f, ContextHandle);
		if (!SpecHandle.IsValid())
		{
			continue;
		}

		const FActiveGameplayEffectHandle ActiveEffectHandle =
			AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		if (ActiveEffectHandle.IsValid())
		{
			MagneticDamageEffectHandles.Add(AbilitySystemComponentKey, ActiveEffectHandle);
		}
	}
}

void UMetropiaBoardRuleComponent::RemoveMagneticDamageToAllPlayer()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	for (auto It = MagneticDamageEffectHandles.CreateIterator(); It; ++It)
	{
		UAbilitySystemComponent* AbilitySystemComponent = It.Key().Get();
		if (IsValid(AbilitySystemComponent) && It.Value().IsValid())
		{
			AbilitySystemComponent->RemoveActiveGameplayEffect(It.Value());
		}

		It.RemoveCurrent();
	}
}

/**
 * @brief 현재 위치의 플랫폼 상태가 있는지 확인하는 함수
 * @authors 이성호
 * @param ps 플레이어 상태 클래스
 * @param platformState 비교할 상태
 * @return platformState 존재 여부
 */
bool UMetropiaBoardRuleComponent::IsPlayerPlatformHasState(AMetropiaDungeonPlayerState* ps,
                                                                 EPlatformStateType platformState)
{
	if (!ps)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardRuleComponent::IsPlayerPlatformHasState player state is nullptr"));
		return false;
	}
	
	FSubwayLocationData data = ps->GetCurrentLocationData();

	if (!data.nodeActor)
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaBattleBoardRuleComponent::IsPlayerPlatformHasState nodeActor is nullptr"));
		return false;
	}

	const int32 stateFlags = data.nodeActor->GetPlatformStateFlag();

	return (stateFlags & static_cast<int32>(platformState)) != 0;
}
