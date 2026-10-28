#include "MetropiaSpiderDescentComponent.h"

#include "CableComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

UMetropiaSpiderDescentComponent::UMetropiaSpiderDescentComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(true);
	// 양 끝의 기울기가 0인 삼차 커브로 기존 가속·감속을 유지한다.
	FRichCurve* MovementCurve = DescentCurve.GetRichCurve();
	for (const float Progress : {0.f, 1.f})
	{
		FRichCurveKey& Key = MovementCurve->GetKey(MovementCurve->AddKey(Progress, Progress));
		Key.InterpMode = RCIM_Cubic;
		Key.TangentMode = RCTM_User;
		Key.ArriveTangent = Key.LeaveTangent = 0.f;
	}
	FadeCurve.GetRichCurve()->AddKey(0.f, 0.f);
	FadeCurve.GetRichCurve()->AddKey(1.f, 1.f);
}

void UMetropiaSpiderDescentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMetropiaSpiderDescentComponent, DescentState);
}

bool UMetropiaSpiderDescentComponent::CacheOwnerComponents()
{
	if (bCached)
	{
		return true;
	}
	Character = Cast<ACharacter>(GetOwner());
	Cable = GetOwner() ? GetOwner()->FindComponentByClass<UCableComponent>() : nullptr;
	if (!Character || !Cable)
	{
		return false;
	}
	OriginalMeshLocation = Character->GetMesh()->GetRelativeLocation();
	OriginalMeshRotation = Character->GetMesh()->GetRelativeRotation().Quaternion();
	bOriginalPauseAnims = Character->GetMesh()->bPauseAnims;
	OriginalCollision = Character->GetCapsuleComponent()->GetCollisionEnabled();
	Cable->SetAbsolute(true, true, true);
	Cable->bAttachStart = true;
	Cable->bAttachEnd = true;
	Cable->bResetAfterTeleport = true;
	Cable->bTeleportAfterReattach = true;
	Cable->SetAttachEndToComponent(Character->GetMesh(), WebSocketName);
	Cable->EndLocation = WebEndOffset;
	AddTickPrerequisiteComponent(Character->GetCharacterMovement());
	Cable->AddTickPrerequisiteComponent(this);
	Cable->AddTickPrerequisiteComponent(Character->GetMesh());
	bCached = true;
	return true;
}

void UMetropiaSpiderDescentComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!CacheOwnerComponents())
	{
		return;
	}
	Cable->SetVisibility(false);
	Cable->SetComponentTickEnabled(false);
	if (GetOwner()->HasAuthority() && bUseCeilingDescent)
	{
		InitializeHanging();
	}
	else if (DescentState.Phase != EMetropiaSpiderDescentPhase::Disabled)
	{
		OnRep_DescentState();
	}
}

void UMetropiaSpiderDescentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	LeaveHangingIdle();
	Super::EndPlay(EndPlayReason);
}

float UMetropiaSpiderDescentComponent::GetServerTime() const
{
	if (const AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		return GameState->GetServerWorldTimeSeconds();
	}
	return GetWorld()->GetTimeSeconds();
}

bool UMetropiaSpiderDescentComponent::IsSuspended() const
{
	return DescentState.Phase == EMetropiaSpiderDescentPhase::Hanging ||
		DescentState.Phase == EMetropiaSpiderDescentPhase::Waiting ||
		DescentState.Phase == EMetropiaSpiderDescentPhase::Descending ||
		DescentState.Phase == EMetropiaSpiderDescentPhase::Rotating ||
		DescentState.Phase == EMetropiaSpiderDescentPhase::Landing;
}

void UMetropiaSpiderDescentComponent::SetPhase(EMetropiaSpiderDescentPhase Phase)
{
	DescentState.Phase = Phase;
	OnRep_DescentState();
	GetOwner()->ForceNetUpdate();
}

void UMetropiaSpiderDescentComponent::SuspendMovement()
{
	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	Movement->StopMovementImmediately();
	Movement->ClearAccumulatedForces();
	Movement->DisableMovement();
	// 발동 전 피격 판정은 유지하되, 하강 위치를 물리 충돌이 밀어내지 않도록 한다.
	Character->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Character->GetMesh()->bPauseAnims = true;
}

void UMetropiaSpiderDescentComponent::InitializeHanging()
{
	if (!GetOwner()->HasAuthority() || !bUseCeilingDescent || !CacheOwnerComponents() ||
		DescentState.Phase != EMetropiaSpiderDescentPhase::Disabled)
	{
		return;
	}
	CacheFadeSettings();
	DescentState.HangingRotationAngles = FVector(HangingRotation.Pitch, HangingRotation.Yaw, HangingRotation.Roll);
	DescentState.StartLocation = Character->GetActorLocation();
	DescentState.AnchorLocation = DescentState.StartLocation + Character->GetActorRotation().RotateVector(CeilingAnchorOffset);
	DescentState.Duration = FMath::Max(0.5f, DescentDuration);
	DescentState.LandingPause = FMath::Max(0.f, LandingPause);
	SetPhase(EMetropiaSpiderDescentPhase::Hanging);
}

bool UMetropiaSpiderDescentComponent::StartDescent(float ActivationDelay)
{
	if (!GetOwner()->HasAuthority() || !bUseCeilingDescent)
	{
		return false;
	}
	InitializeHanging();
	if (DescentState.Phase != EMetropiaSpiderDescentPhase::Hanging)
	{
		return false;
	}
	FHitResult Floor;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(MetropiaSpiderFloor), false, Character);
	const float HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Start = DescentState.StartLocation - FVector(0.f, 0.f, HalfHeight + 5.f);
	if (!GetWorld()->LineTraceSingleByObjectType(Floor, Start, Start - FVector(0.f, 0.f, FloorTraceDistance),
		FCollisionObjectQueryParams(ECC_WorldStatic), Query) || Floor.ImpactNormal.Z < Character->GetCharacterMovement()->GetWalkableFloorZ())
	{
		UE_LOG(LogTemp, Warning, TEXT("Spider descent: no walkable floor below %s"), *Character->GetName());
		return false;
	}
	DescentState.LandingLocation = Floor.ImpactPoint + FVector(0.f, 0.f, HalfHeight + 2.f);
	if (DescentState.LandingLocation.Z >= DescentState.StartLocation.Z)
	{
		return false;
	}
	// 시작점과 착지점 사이의 장애물도 캡슐로 검사해 벽이나 중간 발판을 통과하지 않는다.
	FHitResult Obstruction;
	if (GetWorld()->SweepSingleByObjectType(Obstruction, DescentState.StartLocation, DescentState.LandingLocation,
		FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic),
		FCollisionShape::MakeCapsule(Character->GetCapsuleComponent()->GetScaledCapsuleRadius(), HalfHeight), Query))
	{
		UE_LOG(LogTemp, Warning, TEXT("Spider descent: blocked drop path for %s"), *Character->GetName());
		return false;
	}
	// 발동 직전에 변경한 블루프린트 설정도 반영하고, 계산한 시간은 클라이언트에 동일하게 복제한다.
	const float DropDistance = DescentState.StartLocation.Z - DescentState.LandingLocation.Z;
	DescentState.Duration = DescentSpeed > 0.f ?
		FMath::Max(0.01f, DropDistance / DescentSpeed) : FMath::Max(0.5f, DescentDuration);
	// 독립된 회전 시간도 복제하여 서버와 클라이언트가 같은 시각에 자세를 되돌린다.
	DescentState.FlipDuration = FMath::Max(0.01f, FMath::Max(0.01f, FlipDuration) / FMath::Max(0.2f, FlipSpeedMultiplier));
	DescentState.LandingPause = FMath::Max(0.f, LandingPause);
	CacheFadeSettings();
	// 발동 이후 블루프린트나 외부 커브 에셋이 바뀌어도 현재 하강 경로는 유지한다.
	ActiveDescentCurve = *DescentCurve.GetRichCurveConst();
	DescentState.WaitDuration = FMath::Max(0.f, ActivationDelay);
	DescentState.StartServerTime = GetServerTime();
	SetPhase(DescentState.WaitDuration > 0.f ? EMetropiaSpiderDescentPhase::Waiting : EMetropiaSpiderDescentPhase::Descending);
	return true;
}

void UMetropiaSpiderDescentComponent::UpdatePresentation(float DescentAlpha, float RotationAlpha)
{
	USkeletalMeshComponent* Mesh = Character->GetMesh();
	const float Upright = FMath::SmoothStep(0.f, 1.f, RotationAlpha);
	FVector HangingLocation = OriginalMeshLocation;
	HangingLocation.Z = -HangingLocation.Z;
	Mesh->SetRelativeLocation(FMath::Lerp(HangingLocation, OriginalMeshLocation, Upright));
	// 배치한 각도의 부호를 유지해 180도 경계에서도 회전 경로를 다시 선택하지 않는다.
	const FVector PoseAngles = DescentState.HangingRotationAngles * (1.f - Upright);
	const FRotator PoseRotation(PoseAngles.X, PoseAngles.Y, PoseAngles.Z);
	FQuat PresentedRotation = OriginalMeshRotation * PoseRotation.Quaternion();
	if (DescentState.Phase == EMetropiaSpiderDescentPhase::Descending && DescentAlpha > 0.f && DescentAlpha < 1.f)
	{
		// 회전 단계에서는 이 수식 자체를 계산하지 않아 sin(PI)의 잔여값도 완전히 제거한다.
		const float Elapsed = FMath::Max(0.f, GetServerTime() - DescentState.StartServerTime - DescentState.WaitDuration);
		const float Sway = FMath::Sin(Elapsed * 2.1f) * 5.f * FMath::Sin(PI * DescentAlpha);
		PresentedRotation *= FRotator(0.f, 0.f, Sway).Quaternion();
	}
	Mesh->SetRelativeRotation(PresentedRotation);
	UpdateDescentFade(DescentAlpha);
	Cable->SetWorldLocationAndRotation(DescentState.AnchorLocation, FRotator::ZeroRotator);
	const FVector End = Mesh->GetSocketTransform(WebSocketName).TransformPosition(WebEndOffset);
	Cable->CableLength = FMath::Max(1.f, FVector::Distance(DescentState.AnchorLocation, End) * 1.015f);
}

void UMetropiaSpiderDescentComponent::UpdatePresentationFromState()
{
	const float Elapsed = GetServerTime() - DescentState.StartServerTime - DescentState.WaitDuration;
	const bool bBeforeDescent = DescentState.Phase == EMetropiaSpiderDescentPhase::Hanging ||
		DescentState.Phase == EMetropiaSpiderDescentPhase::Waiting;
	const float DescentAlpha = bBeforeDescent ? 0.f : FMath::Clamp(Elapsed / DescentState.Duration, 0.f, 1.f);
	// 늦게 도착한 상태나 도중에 접속한 클라이언트도 서버 시각으로 회전 진행률을 복원한다.
	const float RotationAlpha = DescentState.Phase == EMetropiaSpiderDescentPhase::Rotating ?
		FMath::Clamp((Elapsed - DescentState.Duration) / DescentState.FlipDuration, 0.f, 1.f) :
		(DescentState.Phase == EMetropiaSpiderDescentPhase::Landing ? 1.f : 0.f);
	UpdatePresentation(DescentAlpha, RotationAlpha);
}

void UMetropiaSpiderDescentComponent::CacheFadeSettings()
{
	DescentState.bUseDescentFade = bUseDescentFade;
	DescentState.FadeProgressRange = FadeProgressRange;
	DescentState.FadeCurve = *FadeCurve.GetRichCurveConst();
}

void UMetropiaSpiderDescentComponent::InitializeFadeMaterials()
{
	if (bFadeMaterialsReady || !bUseCeilingDescent || GetNetMode() == NM_DedicatedServer || !CacheOwnerComponents()) return;
	USkeletalMeshComponent* Mesh = Character->GetMesh();
	for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
	{
		UMaterialInterface* Material = Mesh->GetMaterial(Slot);
		float OriginalOpacity = 1.f;
		if (!Material || !Material->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Opacity")), OriginalOpacity)) continue;
		// 사망 연출이 참조하는 인스턴스를 교체하지 않고 같은 머티리얼에 별도 파라미터만 적용한다.
		UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Material);
		if (!Instance) Instance = Mesh->CreateDynamicMaterialInstance(Slot);
		if (Instance)
		{
			FadeMaterialInstances.Add(Instance);
			OriginalFadeOpacities.Add(OriginalOpacity);
		}
	}
	bFadeMaterialsReady = true;
	if (GetOwner()->HasAuthority() && DescentState.Phase == EMetropiaSpiderDescentPhase::Hanging) CacheFadeSettings();
	if (IsSuspended()) UpdatePresentationFromState();
	else UpdateDescentFade(DescentState.Phase == EMetropiaSpiderDescentPhase::Finished ? 1.f : 0.f);
}

void UMetropiaSpiderDescentComponent::RestoreFadeOpacity()
{
	if (!bHasAppliedFade) return;
	for (int32 Slot = 0; Slot < FadeMaterialInstances.Num(); ++Slot)
	{
		if (FadeMaterialInstances[Slot]) FadeMaterialInstances[Slot]->SetScalarParameterValue(TEXT("Opacity"), OriginalFadeOpacities[Slot]);
	}
	bHasAppliedFade = false;
}

void UMetropiaSpiderDescentComponent::UpdateDescentFade(float DescentAlpha)
{
	// 사용 여부는 실행 도중 꺼도 복원되도록 서버가 변경을 전달한다. 구간과 커브는 발동 시 고정한다.
	if (GetOwner()->HasAuthority() && DescentState.bUseDescentFade != bUseDescentFade)
	{
		DescentState.bUseDescentFade = bUseDescentFade;
		GetOwner()->ForceNetUpdate();
	}
	if (!bFadeMaterialsReady) return;
	const bool bEnabled = DescentState.Phase == EMetropiaSpiderDescentPhase::Disabled ? bUseDescentFade : DescentState.bUseDescentFade;
	if (!bUseCeilingDescent || !bEnabled || DescentState.Phase == EMetropiaSpiderDescentPhase::Cancelled || Character->GetMesh()->IsSimulatingPhysics())
	{
		RestoreFadeOpacity();
		return;
	}
	float Opacity = 0.f;
	if (DescentState.Phase == EMetropiaSpiderDescentPhase::Descending)
	{
		float Start = FMath::Clamp(static_cast<float>(DescentState.FadeProgressRange.X), 0.f, 1.f);
		float End = FMath::Clamp(static_cast<float>(DescentState.FadeProgressRange.Y), 0.f, 1.f);
		if (End <= Start) { Start = 0.f; End = 1.f; }
		if (DescentAlpha >= End) Opacity = 1.f;
		else if (DescentAlpha > Start)
		{
			const float Progress = (DescentAlpha - Start) / (End - Start);
			const float Value = DescentState.FadeCurve.GetNumKeys() > 0 ? DescentState.FadeCurve.Eval(Progress) : Progress;
			Opacity = FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.f, 1.f) : Progress;
		}
	}
	else if (DescentState.Phase == EMetropiaSpiderDescentPhase::Rotating || DescentState.Phase == EMetropiaSpiderDescentPhase::Landing || DescentState.Phase == EMetropiaSpiderDescentPhase::Finished)
	{
		Opacity = 1.f;
	}
	for (UMaterialInstanceDynamic* Instance : FadeMaterialInstances)
	{
		if (Instance) Instance->SetScalarParameterValue(TEXT("Opacity"), Opacity);
	}
	bHasAppliedFade = true;
}

void UMetropiaSpiderDescentComponent::RestorePresentation()
{
	if (Character->GetMesh()->IsSimulatingPhysics())
	{
		return;
	}
	Character->GetMesh()->SetRelativeLocationAndRotation(OriginalMeshLocation, OriginalMeshRotation);
	Character->GetMesh()->bPauseAnims = bOriginalPauseAnims;
	Character->GetCapsuleComponent()->SetCollisionEnabled(OriginalCollision);
}

void UMetropiaSpiderDescentComponent::EnterHangingIdle()
{
	// 천장 대기 자세는 한 번만 적용하고 컴포넌트 틱은 끈다. 틱이 없으면 CMC 스무딩이 메시를 덮어써도 되돌릴 수 없다.
	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	if (!OriginalSmoothingMode.IsSet())
	{
		OriginalSmoothingMode = Movement->NetworkSmoothingMode;
	}
	Movement->NetworkSmoothingMode = ENetworkSmoothingMode::Disabled;

	const bool bShowCable = GetNetMode() != NM_DedicatedServer;
	Cable->SetVisibility(bShowCable);
	UpdatePresentationFromState();
	SetComponentTickEnabled(false);

	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(HangingCableSettleTimer);
	if (!bShowCable || HangingCableSettleTime <= 0.f)
	{
		Cable->SetComponentTickEnabled(false);
		return;
	}
	// 거미줄은 입자 시뮬레이션이 안정될 때까지만 틱을 유지한다.
	Cable->SetComponentTickEnabled(true);
	Timers.SetTimer(HangingCableSettleTimer, this, &UMetropiaSpiderDescentComponent::OnHangingCableSettled, HangingCableSettleTime, false);
}

void UMetropiaSpiderDescentComponent::LeaveHangingIdle()
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HangingCableSettleTimer);
	}
	if (OriginalSmoothingMode.IsSet())
	{
		if (IsValid(Character) && Character->GetCharacterMovement())
		{
			Character->GetCharacterMovement()->NetworkSmoothingMode = OriginalSmoothingMode.GetValue();
		}
		OriginalSmoothingMode.Reset();
	}
}

void UMetropiaSpiderDescentComponent::OnHangingCableSettled()
{
	// 대기 도중 하강이 시작됐다면 거미줄 틱을 계속 사용해야 한다.
	if (DescentState.Phase == EMetropiaSpiderDescentPhase::Hanging && Cable)
	{
		Cable->SetComponentTickEnabled(false);
	}
}

void UMetropiaSpiderDescentComponent::OnRep_DescentState()
{
	if (!CacheOwnerComponents())
	{
		return;
	}
	if (DescentState.Phase != EMetropiaSpiderDescentPhase::Hanging)
	{
		LeaveHangingIdle();
	}
	if (IsSuspended())
	{
		SuspendMovement();
		Cable->SetAttachEndToComponent(Character->GetMesh(), WebSocketName);
		Cable->EndLocation = WebEndOffset;
		if (DescentState.Phase == EMetropiaSpiderDescentPhase::Hanging)
		{
			EnterHangingIdle();
			return;
		}
		Cable->SetVisibility(GetNetMode() != NM_DedicatedServer);
		Cable->SetComponentTickEnabled(GetNetMode() != NM_DedicatedServer);
		SetComponentTickEnabled(true);
		UpdatePresentationFromState();
	}
	else if (DescentState.Phase == EMetropiaSpiderDescentPhase::Finished)
	{
		RestorePresentation();
		UpdateDescentFade(1.f);
		if (!Character->GetMesh()->IsSimulatingPhysics())
		{
			Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
		Cable->SetAttachEndToComponent(nullptr);
		Cable->SetWorldLocationAndRotation(DescentState.AnchorLocation, FRotator::ZeroRotator);
		Cable->EndLocation = DescentState.ReleasedEnd - DescentState.AnchorLocation;
		SetComponentTickEnabled(true);
	}
	else
	{
		if (DescentState.Phase == EMetropiaSpiderDescentPhase::Cancelled)
		{
			RestorePresentation();
			RestoreFadeOpacity();
		}
		Cable->SetVisibility(false);
		Cable->SetComponentTickEnabled(false);
		SetComponentTickEnabled(false);
	}
}

void UMetropiaSpiderDescentComponent::CancelDescent()
{
	if (GetOwner()->HasAuthority() && DescentState.Phase != EMetropiaSpiderDescentPhase::Disabled)
	{
		SetPhase(EMetropiaSpiderDescentPhase::Cancelled);
	}
}

float UMetropiaSpiderDescentComponent::EvaluateDescentProgress(float TimeAlpha) const
{
	// 끝점은 커브 값과 무관하게 보장하고, 잘못된 값은 기존 가속·감속으로 대체한다.
	if (TimeAlpha <= 0.f) return 0.f;
	if (TimeAlpha >= 1.f) return 1.f;
	const float Fallback = TimeAlpha * TimeAlpha * (3.f - 2.f * TimeAlpha);
	const float Value = ActiveDescentCurve.GetNumKeys() > 0 ? ActiveDescentCurve.Eval(TimeAlpha) : Fallback;
	return FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.f, 1.f) : Fallback;
}

void UMetropiaSpiderDescentComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	if (!CacheOwnerComponents())
	{
		return;
	}
	if (IsSuspended())
	{
		// 피격 넉백이나 외부 이동 요청이 하강 및 회전 도중 낙하/추격을 시작하지 못하게 한다.
		SuspendMovement();
		const float Elapsed = GetServerTime() - DescentState.StartServerTime;
		const float Alpha = DescentState.Phase == EMetropiaSpiderDescentPhase::Hanging ? 0.f :
			FMath::Clamp((Elapsed - DescentState.WaitDuration) / DescentState.Duration, 0.f, 1.f);
		if (GetOwner()->HasAuthority())
		{
			if (DescentState.Phase == EMetropiaSpiderDescentPhase::Waiting && Elapsed >= DescentState.WaitDuration)
			{
				SetPhase(EMetropiaSpiderDescentPhase::Descending);
			}
			if (DescentState.Phase == EMetropiaSpiderDescentPhase::Descending)
			{
				const float MovementProgress = EvaluateDescentProgress(Alpha);
				FVector Position = FMath::Lerp(DescentState.StartLocation, DescentState.LandingLocation, MovementProgress);
				const float Envelope = FMath::Sin(PI * Alpha);
				const float Time = Elapsed - DescentState.WaitDuration;
				Position.X += FMath::Sin(Time * 2.1f) * SwayAmplitude * Envelope;
				Position.Y += FMath::Sin(Time * 1.6f) * SwayAmplitude * 0.5f * Envelope;
				Character->SetActorLocation(Position);
				if (Alpha >= 1.f)
				{
					Character->SetActorLocation(DescentState.LandingLocation);
					SetPhase(EMetropiaSpiderDescentPhase::Rotating);
				}
			}
			if (DescentState.Phase == EMetropiaSpiderDescentPhase::Rotating || DescentState.Phase == EMetropiaSpiderDescentPhase::Landing)
			{
				// 하강 완료 후에는 액터 위치를 고정하고 메시의 자세와 높이만 부드럽게 복원한다.
				Character->SetActorLocation(DescentState.LandingLocation);
			}
			if (DescentState.Phase == EMetropiaSpiderDescentPhase::Rotating &&
				Elapsed >= DescentState.WaitDuration + DescentState.Duration + DescentState.FlipDuration)
			{
				SetPhase(EMetropiaSpiderDescentPhase::Landing);
			}
			if (DescentState.Phase == EMetropiaSpiderDescentPhase::Landing &&
				Elapsed >= DescentState.WaitDuration + DescentState.Duration + DescentState.FlipDuration + DescentState.LandingPause)
			{
				RestorePresentation();
				DescentState.ReleasedEnd = Character->GetMesh()->GetSocketTransform(WebSocketName).TransformPosition(WebEndOffset);
				DescentState.ReleaseServerTime = GetServerTime();
				SetPhase(EMetropiaSpiderDescentPhase::Finished);
				OnDescentFinished.Broadcast();
				return;
			}
		}
		UpdatePresentationFromState();
	}
	else if (DescentState.Phase == EMetropiaSpiderDescentPhase::Finished)
	{
		const float Alpha = FMath::Clamp((GetServerTime() - DescentState.ReleaseServerTime) / 0.8f, 0.f, 1.f);
		Cable->EndLocation = FMath::Lerp(DescentState.ReleasedEnd - DescentState.AnchorLocation, FVector::ZeroVector, Alpha);
		Cable->CableLength = FMath::Max(1.f, Cable->EndLocation.Size() * 1.015f);
		if (Alpha >= 1.f)
		{
			Cable->SetVisibility(false);
			Cable->SetComponentTickEnabled(false);
			SetComponentTickEnabled(false);
		}
	}
}
