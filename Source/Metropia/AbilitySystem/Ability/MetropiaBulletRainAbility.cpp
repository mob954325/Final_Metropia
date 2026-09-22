#include "MetropiaBulletRainAbility.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitConfirmCancel.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Metropia/Actor/Effect/MetropiaBulletRainField.h"
#include "Metropia/Actor/Effect/MetropiaGroundTargetIndicator.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Components/SkeletalMeshComponent.h"


namespace MetropiaBulletRainLog
{
	// 프로젝트의 다른 GAS 로그와 같은 카테고리/접두사를 쓴다. 한 번에 같이 필터링하려는 것이다.
	static FString Bool(bool bValue) { return bValue ? TEXT("true") : TEXT("false"); }
}

#define METROPIA_BULLETRAIN_LOG(Format, ...) 	UE_LOG(LogGameplayTags, Warning, TEXT("[MetropiaGAS][BulletRain] ") Format, ##__VA_ARGS__)

UMetropiaBulletRainAbility::UMetropiaBulletRainAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();

	StartupInputTag = GameplayTags.InputTag_2;

	// 타게팅 중이라는 표시. 입력 컴포넌트가 이 태그를 보고 좌클릭을 확정으로, 우클릭을 취소로
	// 돌려준다. 그래야 타게팅 중에 총이 발사되지 않는다.
	ActivationOwnedTags.AddTag(GameplayTags.State_SkillTargeting);

	// 구르는 중에는 켤 수 없다. 다른 어빌리티들과 같은 규칙이다.
	ActivationBlockedTags.AddTag(GameplayTags.State_Rolling);
	ActivationBlockedTags.AddTag(GameplayTags.State_SkillTargeting);

	// 총구 화염과 총구 자리는 사격 어빌리티가 쓰는 것과 같은 것을 쓴다.
	// 이미 화면에 잘 나오는 것이 확인된 연출이다.
	//
	// Niagara 태그는 FMetropiaGameplayTags에 멤버가 없다(데이터애셋에서만 쓰인다).
	// AMetropiaBulletRainField가 하는 것과 같이 이름으로 요청한다.
	MuzzleNiagaraTag = FGameplayTag::RequestGameplayTag(FName("Niagara.Weapon.MuzzleFlash"), false);
	MuzzleSocketTag = GameplayTags.CombatSocket_Weapon;
}

FVector UMetropiaBulletRainAbility::ClampTargetLocation(
	const FVector& Origin, const FVector& Cursor, float MaxDistance)
{
	FVector Offset = Cursor - Origin;

	// 높이는 찍은 자리를 그대로 쓴다. 여기서 Z를 건드리면 경사에서 원이 공중에 뜬다.
	const double Height = Offset.Z;
	Offset.Z = 0.0;

	const double Distance = Offset.Size();

	// 사거리가 없거나 이미 안쪽이거나 방향이 없으면 그대로 둔다. 0으로 나누지 않는다.
	if (MaxDistance <= 0.f || Distance <= MaxDistance || Distance <= KINDA_SMALL_NUMBER)
	{
		return Cursor;
	}

	const FVector Clamped = Offset / Distance * MaxDistance;

	return Origin + FVector(Clamped.X, Clamped.Y, Height);
}

float UMetropiaBulletRainAbility::ResolveIndicatorUpdateInterval(float DesiredInterval)
{
	// 한 프레임보다 촘촘할 필요는 없지만, 0으로는 절대 내려가면 안 된다.
	constexpr float MinimumInterval = 0.001f;

	return DesiredInterval > MinimumInterval ? DesiredInterval : MinimumInterval;
}

float UMetropiaBulletRainAbility::ComputeSkyShotInterval(const float InCastDuration, const int32 ShotCount)
{
	if (ShotCount <= 0 || InCastDuration <= 0.f)
	{
		return 0.f;
	}

	return InCastDuration / static_cast<float>(ShotCount);
}

void UMetropiaBulletRainAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	UWorld* World = AvatarActor ? AvatarActor->GetWorld() : nullptr;

	METROPIA_BULLETRAIN_LOG(TEXT("Activate begin avatar=%s world=%s indicatorClass=%s fieldClass=%s"),
		*GetNameSafe(AvatarActor), *MetropiaBulletRainLog::Bool(World != nullptr),
		*GetNameSafe(IndicatorClass), *GetNameSafe(FieldClass));

	if (!World || !IndicatorClass)
	{
		// 지시자 없이는 어디를 찍는지 보이지 않는다. 시작하지 않는 편이 낫다.
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	Indicator = World->SpawnActor<AMetropiaGroundTargetIndicator>(IndicatorClass);
	METROPIA_BULLETRAIN_LOG(TEXT("indicator spawned=%s radius=%.1f"),
		*GetNameSafe(Indicator), TargetRadius);
	if (Indicator)
	{
		Indicator->SetTargetRadius(TargetRadius);
	}

	if (AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(AvatarActor))
	{
		Character->SetSkyAimPitchOffset(SkyAimPitch);
	}

	// 지시자는 커서를 바짝 따라와야 자연스럽다. 간격이 0이면 타이머가 아예 만들어지지 않으므로
	// 반드시 ResolveIndicatorUpdateInterval을 거친다. ( KAN-720 QA )
	World->GetTimerManager().SetTimer(
		IndicatorTimerHandle, [this]() { UpdateIndicator(); },
		ResolveIndicatorUpdateInterval(IndicatorUpdateInterval), true);

	// 첫 프레임부터 제자리에 있어야 한다. 타이머의 첫 발은 한 간격 뒤에 온다.
	UpdateIndicator();

	// 좌클릭 확정 / 우클릭 취소. UMetropiaAbilityInputComponent가 State.SkillTargeting을 보고
	// 이 경로로 돌려준다. WaitInputPress를 쓰지 않는 이유는 그것이 어빌리티를 켠 입력(2번 키)만
	// 기다리기 때문이다.
	UAbilityTask_WaitConfirmCancel* WaitTask = UAbilityTask_WaitConfirmCancel::WaitConfirmCancel(this);
	METROPIA_BULLETRAIN_LOG(TEXT("confirm task created=%s"), *MetropiaBulletRainLog::Bool(WaitTask != nullptr));
	if (WaitTask)
	{
		WaitTask->OnConfirm.AddDynamic(this, &ThisClass::OnTargetConfirmed);
		WaitTask->OnCancel.AddDynamic(this, &ThisClass::OnTargetCancelled);
		WaitTask->ReadyForActivation();
	}

	METROPIA_BULLETRAIN_LOG(TEXT("Activate end (targeting started)"));
}

void UMetropiaBulletRainAbility::UpdateIndicator()
{
	if (!Indicator)
	{
		return;
	}

	FVector CursorLocation = FVector::ZeroVector;
	if (!GetCursorGroundLocation(CursorLocation))
	{
		return;
	}

	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor)
	{
		return;
	}

	Indicator->UpdateTargetLocation(
		ClampTargetLocation(AvatarActor->GetActorLocation(), CursorLocation, MaxTargetDistance));
}

bool UMetropiaBulletRainAbility::GetCursorGroundLocation(FVector& OutLocation) const
{
	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	APlayerController* PlayerController = ActorInfo ? ActorInfo->PlayerController.Get() : nullptr;
	if (!PlayerController)
	{
		return false;
	}

	// MouseAim(ECC_GameTraceChannel3)은 조준 계통이 쓰는 채널이다. 프로젝트의 다른 커서
	// 트레이스가 전부 이것을 쓴다(MetropiaTargetDataUnderMouse, MetropiaCombatMouseChasing 등).
	// Visibility를 쓰면 적·벽·소품에 전부 맞아서 원이 바닥이 아니라 적 몸에 붙는다. ( KAN-720 QA )
	FHitResult CursorHit;
	if (!PlayerController->GetHitResultUnderCursor(ECC_GameTraceChannel3, true, CursorHit)
		|| !CursorHit.bBlockingHit)
	{
		return false;
	}

	OutLocation = CursorHit.ImpactPoint;
	return true;
}

void UMetropiaBulletRainAbility::OnTargetConfirmed()
{
	METROPIA_BULLETRAIN_LOG(TEXT("OnTargetConfirmed"));

	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	UWorld* World = AvatarActor ? AvatarActor->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	// 지시자가 아직 한 번도 못 움직였으면(원점에 있으면) 그 자리를 쓰지 않는다.
	// 원점으로 스킬이 날아가는 것보다 발밑에 떨어지는 편이 낫다. ( KAN-720 QA )
	ConfirmedTargetLocation = AvatarActor->GetActorLocation();
	if (Indicator && !Indicator->GetActorLocation().IsNearlyZero())
	{
		ConfirmedTargetLocation = Indicator->GetActorLocation();
	}

	// 지시자는 확정 순간 사라진다. 시전 중에도 남아 있으면 이미 정해진 자리를 다시 고를 수 있어 보인다.
	if (Indicator)
	{
		Indicator->Destroy();
		Indicator = nullptr;
	}
	World->GetTimerManager().ClearTimer(IndicatorTimerHandle);

	World->GetTimerManager().SetTimer(
		CastTimerHandle, [this]() { OnCastFinished(); }, FMath::Max(CastDuration, 0.01f), false);

	// 하늘로 쏘는 시늉. 첫 발은 지연 없이 나가야 좌클릭에 바로 반응한 것처럼 보인다.
	const float ShotInterval = ComputeSkyShotInterval(CastDuration, SkyShotCount);
	if (ShotInterval > 0.f)
	{
		SkyShotsRemaining = SkyShotCount;
		World->GetTimerManager().SetTimer(
			SkyShotTimerHandle, [this]() { FireSkyShot(); }, ShotInterval, true, 0.f);
	}
}

void UMetropiaBulletRainAbility::FireSkyShot()
{
	AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(GetAvatarActorFromActorInfo());

	if (Character)
	{
		// 좌우 부호를 매번 바꾼다. 같은 방향으로만 밀면 반동이 아니라 회전으로 보인다.
		const float YawKick = FMath::FRandRange(-SkyShotRecoilYaw, SkyShotRecoilYaw);
		Character->AddSkyAimRecoil(SkyShotRecoilPitch, YawKick);

		SpawnMuzzleFlash(Character);
	}

	--SkyShotsRemaining;

	if (SkyShotsRemaining <= 0)
	{
		if (const AActor* AvatarActor = GetAvatarActorFromActorInfo())
		{
			if (UWorld* World = AvatarActor->GetWorld())
			{
				World->GetTimerManager().ClearTimer(SkyShotTimerHandle);
			}
		}
	}
}

void UMetropiaBulletRainAbility::SpawnMuzzleFlash(AMetropiaCharacter* Character) const
{
	if (!Character || !MuzzleNiagaraTag.IsValid() || !MuzzleSocketTag.IsValid())
	{
		return;
	}

	// 무기 메시에 붙인다. 총구 화염이 그렇게 스폰될 때 화면에 잘 나오는 것이 확인되어 있다.
	USceneComponent* AttachTo = Character->GetWeaponMeshComponent();
	if (!AttachTo)
	{
		AttachTo = Character->GetMesh();
	}

	// 총구 자리는 사격 어빌리티와 같은 경로로 구한다. 소켓 이름을 따로 알 필요가 없다.
	const FVector MuzzleLocation =
		IMetropiaCombatInterface::Execute_GetCombatSocketLocation(Character, MuzzleSocketTag);

	UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAttached(
		Character, MuzzleNiagaraTag, AttachTo, NAME_None,
		MuzzleLocation, FRotator::ZeroRotator, FVector(1.f),
		EAttachLocation::KeepWorldPosition);
}

void UMetropiaBulletRainAbility::OnTargetCancelled()
{
	METROPIA_BULLETRAIN_LOG(TEXT("OnTargetCancelled"));

	// 타게팅만 켰다 끄면 아무 일도 안 일어난 것이다. 쿨다운을 걸지 않는다.
	// 취소가 비용이 되면 플레이어가 키를 누르기를 꺼린다.
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, true);
}

void UMetropiaBulletRainAbility::OnCastFinished()
{
	METROPIA_BULLETRAIN_LOG(TEXT("OnCastFinished target=%s"), *ConfirmedTargetLocation.ToString());

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	UWorld* World = AvatarActor ? AvatarActor->GetWorld() : nullptr;

	if (World && FieldClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = AvatarActor;

		// 바닥에 딱 붙여 스폰하므로 충돌로 밀려나면 안 된다.
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AMetropiaBulletRainField* Field = World->SpawnActor<AMetropiaBulletRainField>(
			FieldClass, ConfirmedTargetLocation, FRotator::ZeroRotator, SpawnParams);
		METROPIA_BULLETRAIN_LOG(TEXT("field spawned=%s"), *GetNameSafe(Field));
		if (Field)
		{
			Field->Activate(
				MakeDamageEffectParamsFromClassDefaults(nullptr),
				TargetRadius, RainDuration, DamageInterval);
		}
	}

	// 쿨다운은 여기서 건다. 실제로 스킬이 나간 시점이다.
	CommitAbilityCooldown(
		GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true);

	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

void UMetropiaBulletRainAbility::CleanUpTargeting()
{
	if (Indicator)
	{
		Indicator->Destroy();
		Indicator = nullptr;
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	if (AvatarActor)
	{
		if (UWorld* World = AvatarActor->GetWorld())
		{
			World->GetTimerManager().ClearTimer(IndicatorTimerHandle);
			World->GetTimerManager().ClearTimer(CastTimerHandle);
		}
	}

	// 상체를 원래대로 돌린다. 이걸 빼먹으면 스킬이 끝나도 계속 하늘을 본다.
	if (AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(AvatarActor))
	{
		Character->SetSkyAimPitchOffset(0.f);

		// 반동이 남은 채로 끝나면 상체가 잠깐 젖혀진 채 평소 자세로 돌아간다.
		Character->ClearSkyAimRecoil();
	}
}

void UMetropiaBulletRainAbility::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	METROPIA_BULLETRAIN_LOG(TEXT("EndAbility cancelled=%s"), *MetropiaBulletRainLog::Bool(bWasCancelled));

	// 어떤 경로로 끝나든(확정, 취소, 사망) 정리는 반드시 돈다.
	CleanUpTargeting();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
