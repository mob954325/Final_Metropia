#include "MetropiaMouseBeam.h"

#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/CollisionChannels.h"
#include "Metropia/GameInstance/MetropiaMathLibrary.h"

// 조준 계통 진단 표시. 몸통/총열/조준점이 각각 어디를 보는지 한눈에 본다.
// 켜기: 콘솔에 `Metropia.DebugAim 1`  /  끄기: `Metropia.DebugAim 0`
static TAutoConsoleVariable<int32> CVarMetropiaDebugAim(
	TEXT("Metropia.DebugAim"),
	0,
	TEXT("1이면 커서 적중 대상/조준점/각도를 화면과 월드에 표시한다. 0이면 끈다."),
	ECVF_Cheat);

namespace MetropiaMouseBeamParam
{
	const FName BeamStart(TEXT("User.BeamStart"));
	const FName BeamEnd(TEXT("User.LazerEnd")); // Niagara 파라미터 이름이 LazerEnd임.
}

UMetropiaMouseBeam::UMetropiaMouseBeam()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UMetropiaMouseBeam::BeginPlay()
{
	Super::BeginPlay();

	CreateBeamComponent();
	DeactivateBeam();
}

void UMetropiaMouseBeam::TickComponent(float DeltaTime, ELevelTick TickType,
                                       FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateBeam();
}

void UMetropiaMouseBeam::SetWeaponComponent(USkeletalMeshComponent* InWeaponComponent)
{
	WeaponComponent = InWeaponComponent;
}

void UMetropiaMouseBeam::SetBeamEnabled(bool bInEnabled)
{
	bBeamEnabled = bInEnabled;

	if (!bBeamEnabled)
	{
		DeactivateBeam();
	}
}

void UMetropiaMouseBeam::CreateBeamComponent()
{
	if (BeamComponent || !BeamSystem || !GetOwner())
	{
		return;
	}

	BeamComponent = NewObject<UNiagaraComponent>(GetOwner(), TEXT("MouseBeamNiagara"));
	if (!BeamComponent)
	{
		return;
	}

	BeamComponent->SetAsset(BeamSystem);
	BeamComponent->SetAutoActivate(false);

	USceneComponent* AttachParent = WeaponComponent ? Cast<USceneComponent>(WeaponComponent.Get()) : GetOwner()->GetRootComponent();
	if (AttachParent)
	{
		BeamComponent->SetupAttachment(AttachParent);
	}

	GetOwner()->AddInstanceComponent(BeamComponent);
	BeamComponent->RegisterComponent();
}

void UMetropiaMouseBeam::UpdateBeam()
{
	if (!CanUseBeam())
	{
		DeactivateBeam();
		return;
	}

	CreateBeamComponent();
	if (!BeamComponent)
	{
		return;
	}

	const FVector BeamStart = WeaponComponent->GetSocketLocation(MuzzleSocketName);

	FVector TargetLocation = FVector::ZeroVector;
	FHitResult CursorHit;
	if (!GetMouseTargetLocation(TargetLocation, &CursorHit))
	{
		DeactivateBeam();
		return;
	}

	DrawAimDiagnostics(CursorHit, TargetLocation, BeamStart);

	// 기본값은 false. true로 켜면 실제 투사체 조준 방향과 달라질 수 있다.
	if (bUseMuzzleHeightForAim)
	{
		TargetLocation.Z = BeamStart.Z;
	}

	// 커서가 캐릭터 가까이면 레이저가 뒤나 바닥으로 꺾인다. 탄과 같은 규칙으로 커서 방향 수평으로 뻗는다. ( KAN-825 )
	if (const AActor* OwnerActor = GetOwner())
	{
		const AMetropiaCharacter* CloseAimCharacter = Cast<AMetropiaCharacter>(OwnerActor);
		const float CloseAimRadius = CloseAimCharacter ? CloseAimCharacter->GetCloseAimRadius() : UMetropiaMathLibrary::DefaultCloseAimRadius;
		TargetLocation = UMetropiaMathLibrary::ResolveMuzzleAimTarget(
			TargetLocation, BeamStart, OwnerActor->GetActorLocation(), OwnerActor->GetActorForwardVector(), CloseAimRadius);
	}

	FVector BeamDirection = (TargetLocation - BeamStart).GetSafeNormal();
	if (BeamDirection.IsNearlyZero())
	{
		DeactivateBeam();
		return;
	}

	// 레이저는 총이 실제로 향한 방향으로 나가야 한다. ( KAN-698 )
	//
	// 예전에는 끝점을 커서 지점으로 삼았는데, 조준 중에는 몸통 회전이 커서를 늦게 따라오므로
	// 총구에서 옆으로 꺾여 나가는 선이 되어 버그처럼 보였다. 상체 오프셋이 커서를 다 덮으면
	// 이 yaw가 커서 방향과 같아지고, 못 덮는 만큼만 총열을 따른다. 어느 쪽이든 선은
	// 항상 총열과 일치한다. 상하 조준은 그대로 두려고 pitch는 건드리지 않는다.
	if (const AMetropiaCharacter* OwnerCharacter = Cast<AMetropiaCharacter>(GetOwner()))
	{
		FRotator BeamRotation = BeamDirection.Rotation();

		// 레이저는 "탄이 갈 방향"을 보여줘야 한다. 조준 방향을 쓴다.
		//
		// [260917] 한때 총열 소켓에서 읽은 방향으로 바꿔 봤으나 오답이었다. 진단 결과 몸통은
		// 조준점을 항상 0.0도로 정확히 보는데, 총 모델만 포즈에 따라 6~34도 옆을 본다.
		// 총열을 따라가게 하면 레이저가 그만큼 커서에서 벗어난다. 총이 조준 방향을 안 보는 것은
		// 애니메이션/부착 문제이고, 레이저를 비틀어 감출 문제가 아니다. (Metropia.DebugAim 참고)
		BeamRotation.Yaw = OwnerCharacter->ClampAimYawToVisual(BeamRotation.Yaw);

		BeamDirection = BeamRotation.Vector();
	}

	FVector BeamEnd = BeamStart + BeamDirection * BeamRange;

	// 예전에는 끝점이 커서가 맞춘 지점이라 벽에서 저절로 멈췄다. 이제는 방향으로 뻗으므로
	// 직접 막지 않으면 벽을 뚫고 나간다. 탄을 막는 채널로 재서 실제 탄착 지점과 맞춘다.
	if (const UWorld* World = GetWorld())
	{
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaMouseBeam), false, GetOwner());
		if (const AActor* OwnerActor = GetOwner())
		{
			TArray<AActor*> AttachedActors;
			OwnerActor->GetAttachedActors(AttachedActors, true, true);
			QueryParams.AddIgnoredActors(AttachedActors);
		}

		FHitResult BeamHit;
		if (World->LineTraceSingleByChannel(BeamHit, BeamStart, BeamEnd, ECC_Projectile, QueryParams))
		{
			BeamEnd = BeamHit.ImpactPoint;
		}
	}

	if (!BeamComponent->IsActive())
	{
		BeamComponent->SetVisibility(true, true);
		BeamComponent->Activate(true);
	}

	BeamComponent->SetVariableVec3(MetropiaMouseBeamParam::BeamStart, BeamStart);
	BeamComponent->SetVariableVec3(MetropiaMouseBeamParam::BeamEnd, BeamEnd);

	if (bDrawDebugBeam)
	{
		DrawDebugLine(GetWorld(), BeamStart, BeamEnd, FColor::Red, false, 0.0f, 0, 1.5f);
	}
}

// 조준 계통 진단 표시. `Metropia.DebugAim 1`로 켠다. 기본은 꺼져 있다.
//
// 보이는 것.
//   1. 커서 광선이 "무엇을" 맞았는가 (보이지 않는 트리거/충돌 볼륨이면 여기서 정체가 드러난다)
//   2. 그 적중점과 최종 조준점이 얼마나 벌어지는가 (높이 평면 때문에 XY가 밀리는 양)
//   3. 몸통 yaw / 총열 yaw / 조준점 방향 yaw 셋 중 어느 것이 어긋나는가
//
// [260917] 이 표시로 밝혀낸 것: 몸통은 조준점을 항상 0.0도로 정확히 본다. 총 모델만 포즈에
// 따라 6~34도 옆을 본다. 레이저를 총열에 붙이면 그만큼 커서에서 벗어나므로, 레이저는
// 조준 방향을 쓰고 총의 어긋남은 애니메이션/부착 쪽에서 따로 잡아야 한다.
void UMetropiaMouseBeam::DrawAimDiagnostics(
	const FHitResult& CursorHit, const FVector& TargetLocation, const FVector& BeamStart) const
{
	if (CVarMetropiaDebugAim.GetValueOnGameThread() == 0)
	{
		return;
	}

	const AMetropiaCharacter* OwnerCharacter = Cast<AMetropiaCharacter>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerCharacter || !World)
	{
		return;
	}

	const FVector ActorLocation = OwnerCharacter->GetActorLocation();

	// 초록: 커서가 실제로 맞은 지점. 빨강: 코드가 조준점으로 삼은 지점. 둘이 멀면 높이 평면이 범인이다.
	if (CursorHit.bBlockingHit)
	{
		DrawDebugSphere(World, CursorHit.ImpactPoint, 18.0f, 10, FColor::Green, false, 0.0f, 0, 1.5f);
	}
	DrawDebugSphere(World, TargetLocation, 22.0f, 10, FColor::Red, false, 0.0f, 0, 1.5f);
	DrawDebugLine(World, ActorLocation, TargetLocation, FColor::Red, false, 0.0f, 0, 1.5f);

	// 파랑: 몸통이 보는 방향. 노랑: 총열이 보는 방향(레이저가 쓰는 값).
	DrawDebugLine(
		World, ActorLocation, ActorLocation + OwnerCharacter->GetActorForwardVector() * 400.0f,
		FColor::Blue, false, 0.0f, 0, 2.0f);

	float BarrelYaw = 0.0f;
	const bool bHasBarrelYaw = OwnerCharacter->GetWeaponBarrelWorldYaw(BarrelYaw);
	if (bHasBarrelYaw)
	{
		DrawDebugLine(
			World, BeamStart, BeamStart + FRotator(0.0f, BarrelYaw, 0.0f).Vector() * 400.0f,
			FColor::Yellow, false, 0.0f, 0, 2.0f);
	}

	const float ActorYaw = OwnerCharacter->GetActorRotation().Yaw;
	const float TargetYaw = (TargetLocation - ActorLocation).Rotation().Yaw;

	const AActor* HitActor = CursorHit.GetActor();
	const UPrimitiveComponent* HitComponent = CursorHit.GetComponent();

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			901, 0.0f, FColor::Green,
			FString::Printf(
				TEXT("[Aim] 커서적중: %s / %s  법선Z=%.2f  보임=%d"),
				*GetNameSafe(HitActor),
				*GetNameSafe(HitComponent),
				CursorHit.ImpactNormal.Z,
				HitComponent ? (HitComponent->IsVisible() ? 1 : 0) : -1));

		GEngine->AddOnScreenDebugMessage(
			902, 0.0f, FColor::Yellow,
			FString::Printf(
				TEXT("[Aim] 적중점->조준점 XY차이=%.1fcm  (적중Z=%.1f 조준Z=%.1f 캐릭터Z=%.1f)"),
				FVector::Dist2D(CursorHit.ImpactPoint, TargetLocation),
				CursorHit.ImpactPoint.Z,
				TargetLocation.Z,
				ActorLocation.Z));

		GEngine->AddOnScreenDebugMessage(
			903, 0.0f, FColor::Cyan,
			FString::Printf(
				TEXT("[Aim] 몸통yaw=%.1f  총열yaw=%.1f(%s)  조준점yaw=%.1f  |몸통-조준점|=%.1f  |총열-조준점|=%.1f"),
				ActorYaw,
				BarrelYaw,
				bHasBarrelYaw ? TEXT("O") : TEXT("X"),
				TargetYaw,
				FMath::Abs(FMath::FindDeltaAngleDegrees(ActorYaw, TargetYaw)),
				FMath::Abs(FMath::FindDeltaAngleDegrees(BarrelYaw, TargetYaw))));

		GEngine->AddOnScreenDebugMessage(
			904, 0.0f, FColor::White,
			FString::Printf(
				TEXT("[Aim] 조준중=%d  (초록=커서적중 빨강=조준점 파랑=몸통 노랑=총열)"),
				OwnerCharacter->IsRangedAiming() ? 1 : 0));
	}
}

void UMetropiaMouseBeam::DeactivateBeam()
{
	if (!BeamComponent)
	{
		return;
	}

	if (BeamComponent->IsActive())
	{
		BeamComponent->DeactivateImmediate();
	}

	BeamComponent->SetVisibility(false, true);
}

bool UMetropiaMouseBeam::CanUseBeam() const
{
	if (!bBeamEnabled || !GetWorld())
	{
		return false;
	}

	if (bOnlyLocalPlayer && !IsOwnerLocallyControlled())
	{
		return false;
	}

	if (!WeaponComponent || !WeaponComponent->GetSkeletalMeshAsset())
	{
		return false;
	}

	return WeaponComponent->DoesSocketExist(MuzzleSocketName);
}

bool UMetropiaMouseBeam::GetMouseTargetLocation(FVector& OutTargetLocation, FHitResult* OutCursorHit) const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn)
	{
		return false;
	}

	APlayerController* PlayerController = Cast<APlayerController>(OwnerPawn->GetController());
	if (!PlayerController)
	{
		return false;
	}

	// UMetropiaTargetDataUnderMouse::SendMouseCursorData와 같은 형태로 가져온다.
	FHitResult CursorHit;
	PlayerController->GetHitResultUnderCursor(MouseTraceChannel.GetValue(), true, CursorHit);

	if (OutCursorHit)
	{
		*OutCursorHit = CursorHit;
	}

	// 총알(UMetropiaRangedAttack)과 동일한 하이브리드 조준점을 사용해 레이저가 실제 탄착 방향과 일치하도록 한다.
	// 커서 광선이 유효하면(트레이스 수행됨) 광선-평면 교차로 조준점을 구한다. 지면/허공 모두 처리.
	if (!CursorHit.TraceStart.Equals(CursorHit.TraceEnd))
	{
		const float CharacterZ = OwnerPawn->GetActorLocation().Z;
		OutTargetLocation = UMetropiaMathLibrary::CalculateHybridAimPosition(CursorHit, CharacterZ);
		return true;
	}

	// 커서 Trace가 아무것도 못 잡은 예외 상황용 fallback.
	FVector MouseWorldLocation = FVector::ZeroVector;
	FVector MouseWorldDirection = FVector::ZeroVector;
	if (PlayerController->DeprojectMousePositionToWorld(MouseWorldLocation, MouseWorldDirection))
	{
		OutTargetLocation = MouseWorldLocation + MouseWorldDirection * BeamRange;
		return true;
	}

	return false;
}

bool UMetropiaMouseBeam::IsOwnerLocallyControlled() const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	return OwnerPawn && OwnerPawn->IsLocallyControlled();
}
