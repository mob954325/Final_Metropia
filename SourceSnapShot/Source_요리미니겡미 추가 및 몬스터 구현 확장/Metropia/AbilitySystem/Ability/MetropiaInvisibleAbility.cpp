#include "MetropiaInvisibleAbility.h"

#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Components/DecalComponent.h"

UMetropiaInvisibleAbility::UMetropiaInvisibleAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	// 투명 상태 태그를 어빌리티가 소유 → IsInvulnerable() 이 이 태그를 읽음
	//    (아래 3번 설명 참고. State_Invisible 태그는 FMetropiaGameplayTags 에 추가 필요)
	// const FMetropiaGameplayTags& Tags = FMetropiaGameplayTags::Get();
	// ActivationOwnedTags.AddTag(Tags.State_Invisible);
}

void UMetropiaInvisibleAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	if (bBlockDamageWhileInvisible)
	{
		// 무적 사용할 내용
	}
	
	ApplyInvisible(AvatarActor);
	
	// 지속시간이 지나면 스스로 종료
	if (InvisibleDuration > 0.f)
	{
		UAbilityTask_WaitDelay* waitTask = UAbilityTask_WaitDelay::WaitDelay(this, InvisibleDuration);
		waitTask->OnFinish.AddDynamic(this, &UMetropiaInvisibleAbility::OnDurationFinished);
		waitTask->ReadyForActivation();
	}
}

void UMetropiaInvisibleAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	RestoreInvisible();
	
	// 무적 해제 함수 ( 태그 등록 )
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

/**
 * @brief 투명화 하는 함수
 * @author 이성호
 * @param Actor 투명화할 엑터
 */
void UMetropiaInvisibleAbility::ApplyInvisible(AActor* AvatarActor)
{
	// 최초 1회만 수집 (이미 캐싱돼 있으면 재사용)
	if (AffectedMaterials.Num() == 0)
	{
		TArray<UMeshComponent*> Meshes;
		AvatarActor->GetComponents<UMeshComponent>(Meshes);

		for (UMeshComponent* Mesh : Meshes)
		{
			if (!Mesh || !Mesh->ComponentHasTag(InvisiableMeshTag)) continue;

			const int32 NumMaterial = Mesh->GetNumMaterials();
			for (int32 i = 0; i < NumMaterial; ++i)
			{
				UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(i);
				if (!MID) continue;
				AffectedMaterials.Add(MID);
			}
			AffectedMeshes.Add(Mesh);
		}
	}

	// 활성화: Opacity 낮추기 (재생성 없음)
	for (UMaterialInstanceDynamic* MID : AffectedMaterials)
	{
		if (MID) MID->SetScalarParameterValue(TEXT("Opacity"), TargetOpacity);		
	}
	
	// 데칼 스폰 
	if (!bKeepMeshShadow && ShadowDecalMaterial)
	{
		SpawnedShadowDecal = NewObject<UDecalComponent>(AvatarActor);
		SpawnedShadowDecal->SetDecalMaterial(ShadowDecalMaterial);
		SpawnedShadowDecal->DecalSize = ShadowDecalSize;
		SpawnedShadowDecal->SetupAttachment(AvatarActor->GetRootComponent());
		SpawnedShadowDecal->SetRelativeLocation(FVector(0.f, 0.f, -88.f)); // 캡슐 반높이만큼
		SpawnedShadowDecal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f)); // 바닥으로 투영
		SpawnedShadowDecal->RegisterComponent();
	}
}

/**
 * @brief 투명화 해제 함수
 * @author 이성호
 */
void UMetropiaInvisibleAbility::RestoreInvisible()
{
	// 복원: Opacity 원상복구만 (배열 유지, 파괴 안 함)
	for (UMaterialInstanceDynamic* MID : AffectedMaterials)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(TEXT("Opacity"), 1.0f);
		}
	}

	AffectedMeshes.Reset();
	if (SpawnedShadowDecal)
	{
		SpawnedShadowDecal->DestroyComponent();
		SpawnedShadowDecal = nullptr;
	}
}

/**
 * @brief 딜레이 종료 콜백 함수
 * @author 이성호
 */
void UMetropiaInvisibleAbility::OnDurationFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
