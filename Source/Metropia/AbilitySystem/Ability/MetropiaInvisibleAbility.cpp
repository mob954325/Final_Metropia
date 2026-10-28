#include "MetropiaInvisibleAbility.h"

#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Metropia/CollisionChannels.h"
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

	// 비활성 중 복구 요청이 남긴 타이머와 플래그를 버린다. 남아 있으면 이후 복구 요청이 영구히 무시된다.
	bIsRestoring = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RestoreInvisibleTimerHandle);
	}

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

	// 취소/강제 종료로 복구 경로를 거치지 않았어도 충돌 응답은 반드시 되돌린다.
	SetProjectileCollisionIgnored(false);

	// 투명도와 그림자 데칼도 마찬가지다. 풀 반납 취소처럼 페이드 도중 끊겨도 반투명으로 남지 않게 한다.
	CurrentOpacity = 1.f;
	for (UMaterialInstanceDynamic* MID : AffectedMaterials)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(TEXT("Opacity"), 1.f);
		}
	}
	if (SpawnedShadowDecal)
	{
		SpawnedShadowDecal->DestroyComponent();
		SpawnedShadowDecal = nullptr;
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

}

void UMetropiaInvisibleAbility::RequestRestoreInvisible()
{
	// 비활성 어빌리티는 복구할 것이 없다. 타이머만 남아 플래그가 굳는 것을 막는다.
	if (!IsActive() || bIsRestoring)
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

		// 페이드 없이 즉시 투명해졌으므로 바로 총알을 통과시킨다.
		SetProjectileCollisionIgnored(true);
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

	// 다시 보이기 시작하는 순간부터 총알에 맞을 수 있다.
	SetProjectileCollisionIgnored(false);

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

/**
 * @brief 완전 투명 구간 동안 총알이 캡슐을 통과하도록 충돌 응답을 바꾸거나 되돌리는 함수
 * @param bIgnore true면 ECC_Projectile 응답을 Ignore로, false면 바꾸기 전 응답으로 복구한다.
 * @details 총알(AMetropiaProjectile)은 캡슐과 겹칠 때만 피격 처리를 하므로, 캡슐의 응답을 Ignore로 두면
 *			겹침 자체가 생기지 않아 데미지와 Destroy 모두 일어나지 않는다. 원래 응답을 저장해 두었다가 되돌린다.
 */
void UMetropiaInvisibleAbility::SetProjectileCollisionIgnored(bool bIgnore)
{
	if (bProjectileCollisionIgnored == bIgnore)
	{
		return;
	}

	if (bIgnore)
	{
		if (!bIgnoreProjectileWhileInvisible)
		{
			return;
		}

		const ACharacter* AvatarCharacter = Cast<ACharacter>(GetAvatarActorFromActorInfo());
		UCapsuleComponent* Capsule = AvatarCharacter ? AvatarCharacter->GetCapsuleComponent() : nullptr;
		if (!Capsule)
		{
			return;
		}

		ProjectileIgnoredCapsule = Capsule;
		CachedProjectileResponse = Capsule->GetCollisionResponseToChannel(ECC_Projectile);
		Capsule->SetCollisionResponseToChannel(ECC_Projectile, ECR_Ignore);
		bProjectileCollisionIgnored = true;
		return;
	}

	if (IsValid(ProjectileIgnoredCapsule))
	{
		ProjectileIgnoredCapsule->SetCollisionResponseToChannel(ECC_Projectile, CachedProjectileResponse);
	}

	ProjectileIgnoredCapsule = nullptr;
	bProjectileCollisionIgnored = false;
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

		// 페이드인이 끝나 완전히 투명해진 시점부터 총알이 통과한다.
		SetProjectileCollisionIgnored(true);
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