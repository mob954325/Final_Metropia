#include "MetropiaInvisibleAbility.h"

#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Components/DecalComponent.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"

UMetropiaInvisibleAbility::UMetropiaInvisibleAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	// 투명 상태 태그를 어빌리티가 소유 → IsInvulnerable() 이 이 태그를 읽음
	ActivationOwnedTags.AddTag(FGameplayTag::RequestGameplayTag(FName(TEXT("Enemy.State.Invisible"))));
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
}

void UMetropiaInvisibleAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	// 무적 해제 함수 ( 태그 등록 )
	UWorld* World = GetWorld();

	if (World)
	{
		FTimerManager& TimerManager =
			World->GetTimerManager();

		TimerManager.ClearTimer(
			ApplyInvisibleTimerHandle
		);

		TimerManager.ClearTimer(
			RestoreInvisibleTimerHandle
		);
	}

	bIsRestoring = false;
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	
}

void UMetropiaInvisibleAbility::RequestRestoreInvisible()
{
	if (bIsRestoring)
	{
		return;
	}

	bIsRestoring = true;

	RestoreInvisible();
}

/**
 * @brief 투명화 하는 함수
 * @author 이성호
 * @param Actor 투명화할 엑터
 */
void UMetropiaInvisibleAbility::ApplyInvisible(AActor* AvatarActor)
{
	// 최초 1회만 수집
	CollectMeshOnce(AvatarActor);

	// 즉시 변경하지 않고 FadeInTime 동안 투명화
	if (FadeInTime > 0.0f)
	{
		CreateApplyInvisibleTimer();
	}
	else
	{
		CurrentOpacity = TargetOpacity;

		for (UMaterialInstanceDynamic* MID : AffectedMaterials)
		{
			if (MID)
			{
				MID->SetScalarParameterValue(TEXT("Opacity"), CurrentOpacity);
			}
		}
	}
	
	CreateShadowDecal(AvatarActor);
}

/**
 * @brief 투명화 해제 함수
 * @author 이성호
 */
void UMetropiaInvisibleAbility::RestoreInvisible()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();

	// 투명화 진행 중이었다면 중지
	TimerManager.ClearTimer(ApplyInvisibleTimerHandle);

	if (FadeOutTime > 0.0f)
	{
		CreateRestoreInvisibleTimer();
	}
	else
	{
		CurrentOpacity = 1.0f;

		for (UMaterialInstanceDynamic* MID : AffectedMaterials)
		{
			if (MID)
			{
				MID->SetScalarParameterValue(
					TEXT("Opacity"),
					CurrentOpacity
				);
			}
		}

		if (SpawnedShadowDecal)
		{
			SpawnedShadowDecal->DestroyComponent();
			SpawnedShadowDecal = nullptr;
		}

		bIsRestoring = false;

		// 복원 완료 후 Ability 종료
		Super::EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			false
		);
	}
}

void UMetropiaInvisibleAbility::CreateShadowDecal(AActor* AvatarActor)
{
	// 그림자용 Decal 생성
	if (!bKeepMeshShadow &&
		ShadowDecalMaterial &&
		!SpawnedShadowDecal)
	{
		SpawnedShadowDecal = NewObject<UDecalComponent>(AvatarActor);

		SpawnedShadowDecal->SetDecalMaterial(ShadowDecalMaterial);
		SpawnedShadowDecal->DecalSize = ShadowDecalSize;

		SpawnedShadowDecal->SetupAttachment(
			AvatarActor->GetRootComponent());

		SpawnedShadowDecal->SetRelativeLocation(
			FVector(0.f, 0.f, -88.f));

		SpawnedShadowDecal->SetRelativeRotation(
			FRotator(-90.f, 0.f, 0.f));

		SpawnedShadowDecal->RegisterComponent();
	}
}

void UMetropiaInvisibleAbility::CollectMeshOnce(AActor* AvatarActor)
{
	if (AffectedMaterials.Num() == 0)
	{
		TArray<UMeshComponent*> Meshes;
		AvatarActor->GetComponents<UMeshComponent>(Meshes);

		for (UMeshComponent* Mesh : Meshes)
		{
			if (!Mesh || !Mesh->ComponentHasTag(InvisiableMeshTag))
			{
				continue;
			}

			const int32 NumMaterial = Mesh->GetNumMaterials();

			for (int32 i = 0; i < NumMaterial; ++i)
			{
				UMaterialInstanceDynamic* MID =
					Mesh->CreateAndSetMaterialInstanceDynamic(i);

				if (!MID)
				{
					continue;
				}

				AffectedMaterials.Add(MID);
			}

			AffectedMeshes.Add(Mesh);
		}
	}
}

/**
 * @brief 딜레이 종료 콜백 함수
 * @author 이성호
 */
void UMetropiaInvisibleAbility::OnDurationFinished()
{
	RequestRestoreInvisible();
}

void UMetropiaInvisibleAbility::OnApplyInvisibleHandle()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (FadeInTime <= 0.0f)
	{
		World->GetTimerManager().ClearTimer(ApplyInvisibleTimerHandle);
		return;
	}

	const float ElapsedTime = World->GetTimeSeconds() - FadeStartTime;

	const float Alpha = FMath::Clamp(
		ElapsedTime / FadeInTime,
		0.0f,
		1.0f
	);

	CurrentOpacity = FMath::Lerp(
		FadeStartOpacity,
		TargetOpacity,
		Alpha
	);
	
	for (UMaterialInstanceDynamic* MID : AffectedMaterials)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(
				TEXT("Opacity"),
				CurrentOpacity
			);
		}
	}

	if (Alpha >= 1.0f)
	{
		CurrentOpacity = TargetOpacity;

		World->GetTimerManager().ClearTimer(
			ApplyInvisibleTimerHandle
		);
	}
}

void UMetropiaInvisibleAbility::OnRestoreInvisibleHandle()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float ElapsedTime = World->GetTimeSeconds() - FadeStartTime;

	const float Alpha = FMath::Clamp(
		ElapsedTime / FadeOutTime,
		0.0f,
		1.0f
	);

	CurrentOpacity = FMath::Lerp(
		FadeStartOpacity,
		1.0f,
		Alpha
	);

	for (UMaterialInstanceDynamic* MID : AffectedMaterials)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(
				TEXT("Opacity"),
				CurrentOpacity
			);
		}
	}

	if (Alpha >= 1.0f)
	{
		CurrentOpacity = 1.0f;

		World->GetTimerManager().ClearTimer(
			RestoreInvisibleTimerHandle
		);

		// 최종값 보장
		for (UMaterialInstanceDynamic* MID : AffectedMaterials)
		{
			if (MID)
			{
				MID->SetScalarParameterValue(
					TEXT("Opacity"),
					1.0f
				);
			}
		}

		if (SpawnedShadowDecal)
		{
			SpawnedShadowDecal->DestroyComponent();
			SpawnedShadowDecal = nullptr;
		}

		bIsRestoring = false;

		// 복원이 끝난 다음 Ability 종료
		Super::EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			false
		);
	}

	for (UMaterialInstanceDynamic* MID : AffectedMaterials)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(
				TEXT("Opacity"),
				CurrentOpacity
			);
		}
	}

	if (Alpha >= 1.0f)
	{
		CurrentOpacity = 1.0f;

		World->GetTimerManager().ClearTimer(
			RestoreInvisibleTimerHandle
		);

		if (SpawnedShadowDecal)
		{
			SpawnedShadowDecal->DestroyComponent();
			SpawnedShadowDecal = nullptr;
		}
	}
}

void UMetropiaInvisibleAbility::CreateApplyInvisibleTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();

	// 복원 중이었다면 중단
	TimerManager.ClearTimer(RestoreInvisibleTimerHandle);

	// 기존 투명화 타이머 초기화
	TimerManager.ClearTimer(ApplyInvisibleTimerHandle);

	// 현재 상태에서부터 투명화 시작
	FadeStartOpacity = CurrentOpacity;
	FadeStartTime = World->GetTimeSeconds();

	TimerManager.SetTimer(
		ApplyInvisibleTimerHandle,
		this,
		&ThisClass::OnApplyInvisibleHandle,
		0.02f,
		true
	);
}

void UMetropiaInvisibleAbility::CreateRestoreInvisibleTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();

	TimerManager.ClearTimer(ApplyInvisibleTimerHandle);
	TimerManager.ClearTimer(RestoreInvisibleTimerHandle);

	FadeStartOpacity = CurrentOpacity;
	FadeStartTime = World->GetTimeSeconds();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT(
			"[Invisible] Restore Start : "
			"Current=%.3f Start=%.3f"
		),
		CurrentOpacity,
		FadeStartOpacity
	);

	TimerManager.SetTimer(
		RestoreInvisibleTimerHandle,
		this,
		&ThisClass::OnRestoreInvisibleHandle,
		0.02f,
		true
	);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[Invisible] Restore Timer Active=%d"),
		TimerManager.IsTimerActive(
			RestoreInvisibleTimerHandle
		)
	);
}