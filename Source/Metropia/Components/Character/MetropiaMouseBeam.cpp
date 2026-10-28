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

	// 빔이 꺼져 있는 동안 틱이 하던 일은 이미 꺼진 빔을 다시 끄는 것뿐이다. 켜질 때만 돌린다. ( 261016 )
	SetComponentTickEnabled(bBeamEnabled || !UMetropiaMathLibrary::ArePlayerOptimizationsEnabled());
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
	SetComponentTickEnabled(bBeamEnabled || !UMetropiaMathLibrary::ArePlayerOptimizationsEnabled());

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

	// 구르는 동안(구르기 자세가 블렌드 아웃되는 동안 포함)은 레이저를 끈다. 구르기 모션의 총이 엉뚱한 쪽을 가리켜
	// 레이저가 이상하게 꺾였다. 구르기가 끝나고 조준 중이면 다음 프레임에 다시 켜진다. ( 261024 : KAN-1049 )
	if (const AMetropiaCharacter* RollingCharacter = Cast<AMetropiaCharacter>(GetOwner()); RollingCharacter && RollingCharacter->IsRollingVisually())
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

	// 캐릭터면 거리 곡선으로 정한 각도의 점을 겨눈다. 상체가 같은 점을 보므로 몸과 레이저가 함께 천천히 숙인다.
	// 아주 가까우면 그 점이 몸과 평행한 방향으로 넘어간다. 탄과 같은 규칙이다. ( KAN-825, KAN-944 )
	// 캐릭터가 아니면 예전 근접 규칙(반경 안은 커서 지점)을 쓴다.
	const AMetropiaCharacter* CurvedAimCharacter = Cast<AMetropiaCharacter>(GetOwner());

	// 커서가 몸에 너무 가까우면 아예 포인팅하지 않는다. 몸통만 커서 쪽으로 돈다. ( KAN-944 )
	// 그 거리에서는 총구가 커서를 겨눌 수 없어, 어떻게 그려도 레이저가 총에서 꺾이거나 엉뚱한 곳을 가리켰다.
	float CursorDistance = TNumericLimits<float>::Max();
	if (CurvedAimCharacter)
	{
		FVector UnusedAim;
		if (CurvedAimCharacter->GetMouseAimTargetLocation(UnusedAim, UMetropiaMathLibrary::DefaultAimHeightOffset, nullptr, &CursorDistance))
		{
			bInsideNoAimZone = ComputeInsideNoAimZone(bInsideNoAimZone, CursorDistance, CurvedAimCharacter->GetMinAimDistance(), NoAimZoneHysteresis);
		}
		// 조준 Control Rig가 총구를 레이저 목표에 직접 맞추는 동안은 숨기지 않는다. 조준 중에는 레이저가 항상 보여야 한다. ( KAN-1031 )
		if (bInsideNoAimZone && !CurvedAimCharacter->IsWeaponAimRigDriving())
		{
			DeactivateBeam();
			return;
		}
	}

	FVector CurvedTarget;
	const bool bHasCurvedTarget = CurvedAimCharacter && CurvedAimCharacter->GetCurvedMuzzleAimLocation(BeamStart, CurvedTarget);
	if (bHasCurvedTarget)
	{
		TargetLocation = CurvedTarget;
	}
	else if (const AActor* OwnerActor = GetOwner())
	{
		const FVector* CursorPoint = CursorHit.bBlockingHit ? &CursorHit.ImpactPoint : nullptr;
		TargetLocation = UMetropiaMathLibrary::ResolveMuzzleAimTarget(
			TargetLocation, BeamStart, OwnerActor->GetActorLocation(), OwnerActor->GetActorForwardVector(),
			UMetropiaMathLibrary::DefaultCloseAimRadius, UMetropiaMathLibrary::DefaultCloseAimBlendRatio, CursorPoint);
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
	//
	// 곡선 목표가 있으면 자르지 않는다. 목표는 카메라→커서 광선 위라 그대로 두면 끝점이 화면상 커서다.
	// 여기서 yaw를 자르면 끝점이 광선 밖으로 빠져, 가까이 겨눌 때 레이저가 커서가 아닌 엉뚱한 곳을 가리켰다.
	// 몸통은 즉시 돌고 상체 yaw 보정이 총열을 목표에 맞추므로 자를 이유가 없다. 못 맞추는 순간은 아래에서 숨긴다. ( KAN-944 )
	if (const AMetropiaCharacter* OwnerCharacter = bHasCurvedTarget ? nullptr : Cast<AMetropiaCharacter>(GetOwner()))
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

	// 레이저는 총열의 연장선으로만 보여야 한다. 실제 총열과 어긋난 레이저는 그리지 않는다. ( KAN-944 )
	//
	// 아주 가까우면 레이저(총구→커서)가 총이 숙일 수 있는 것보다 가파라, 총은 대각선 아래를 보는데 레이저는
	// 총구에서 바로 땅으로 꺾여 꽂혔다. 각도나 거리로 그 구역을 추정하면 자세·무기마다 어긋나므로,
	// 매 프레임 실제 총열과 레이저의 각도 차를 재서 판단한다. 그래서 꺾임이 생기는 구역은 어디든 자동으로 "포인팅 안 함"이 된다.
	//
	// 각도는 "화면에서" 잰다. 카메라가 위에서 내려다봐서, 3D로는 몇 도인 위아래 차이가 화면에서는 훨씬 크게 꺾여 보였다.
	// 3D 10도 기준으로는 그 사이의 꺾인 레이저가 찰나에 보였다. 플레이어가 보는 그대로 재야 꺾인 프레임이 한 장도 안 나간다.
	// 꺾이면 그 프레임에 바로 끈다. 사격 직후에만(반동이 총을 튕기는 동안) 잠깐 기다려 깜빡이지 않게 한다.
	// 조준 자세일 때만 본다. 그때만 상체가 총열을 목표에 맞춘다. 총을 내린 자세나 하늘 조준 스킬은 원래 총열과 다르다.
	//
	// 커서가 멀면 위아래 꺾임만 본다. 멀리 겨눈 채 마우스를 빨리 돌리면 몸이 따라오는 동안 총열이 좌우로 잠깐 늦어
	// 그 어긋남만으로 레이저가 꺼졌다. 땅으로 꽂히는 꺾임은 위아래 차이라 이렇게 해도 그대로 막힌다.
	if (CurvedAimCharacter && CurvedAimCharacter->ShouldUseAimPose() && FMath::IsNearlyZero(CurvedAimCharacter->GetAimPitchOffset())
		&& !CurvedAimCharacter->IsWeaponAimRigDriving())
	{
		FVector BarrelForward;
		if (CurvedAimCharacter->GetWeaponBarrelWorldForward(BarrelForward))
		{
			if (CursorDistance > BeamYawGuardDistance)
			{
				BarrelForward = AlignBarrelYawToBeam(BeamDirection, BarrelForward);
			}

			const float Deviation = MeasureVisibleBendDegrees(BeamStart, BeamDirection, BarrelForward);
			const bool bRecoilWindow = CurvedAimCharacter->GetSecondsSinceFire() < BeamRecoilGraceSeconds;
			if (GEngine && CVarMetropiaDebugAim.GetValueOnGameThread() != 0)
			{
				GEngine->AddOnScreenDebugMessage(
					905, 0.0f, bHiddenOffBarrel ? FColor::Red : FColor::Green,
					FString::Printf(TEXT("[Aim] 화면상 레이저-총열 꺾임=%.1f도  (끔 %.1f / 켬 %.1f)  숨김=%d  반동중=%d"),
						Deviation, MaxBeamBarrelDeviationDegrees, BeamBarrelReshowDegrees, bHiddenOffBarrel ? 1 : 0, bRecoilWindow ? 1 : 0));
			}

			const UWorld* World = GetWorld();
			bHiddenOffBarrel = ComputeHiddenOffBarrel(
				bHiddenOffBarrel, Deviation,
				World ? World->GetDeltaSeconds() : 0.f, OffBarrelSeconds,
				MaxBeamBarrelDeviationDegrees, BeamBarrelReshowDegrees, bRecoilWindow ? BeamOffBarrelHideDelay : 0.f);
		}
		if (bHiddenOffBarrel)
		{
			DeactivateBeam();
			return;
		}
	}
	else
	{
		bHiddenOffBarrel = false;
		OffBarrelSeconds = 0.f;
	}

	// 조준 Control Rig가 총을 들고 있으면 레이저는 실제 총열 방향으로 쏜다. 몸이 커서를 따라 도는 중(빠르게 돌릴 때)에도
	// 레이저가 총에서 떨어지거나 사라지지 않고 항상 총구에서 나간다. 길이는 커서까지 거리. ( KAN-1031 )
	if (CurvedAimCharacter && CurvedAimCharacter->IsWeaponAimRigDriving())
	{
		// 총열 = 무기 원점 -> 총구(무기 공간 수평 성분). 조준 리그가 맞추는 축과 같다(총구 소켓 회전은 무기마다 제각각이라 쓰지 않는다).
		const FVector MuzzleLocal = WeaponComponent->GetSocketTransform(MuzzleSocketName, RTS_Component).GetLocation();
		const FVector BarrelLocal = FVector(MuzzleLocal.X, MuzzleLocal.Y, 0.f).GetSafeNormal();
		if (!BarrelLocal.IsNearlyZero())
		{
			// 총 포즈가 조준 방향을 아직 못 따라온 프레임(몸이 한 번에 크게 돌 때)에는 총열 대신 조준 방향 쪽으로 섞는다. ( 261027 : KAN-1086 )
			// 벗어난 각도에 따라 서서히 섞는다(1/3 각도 이하면 총열 그대로, 기준 각도 이상이면 조준 방향). 한 번에 갈아 끼우면 경계에서 레이저가 틱 튀었다.
			const FVector BarrelDirection = WeaponComponent->GetComponentTransform().TransformVectorNoScale(BarrelLocal).GetSafeNormal();
			const FVector BarrelFlat = BarrelDirection.GetSafeNormal2D();
			const FVector AimFlat = BeamDirection.GetSafeNormal2D();
			float AimBlend = 0.f;
			if (!BarrelFlat.IsNearlyZero() && !AimFlat.IsNearlyZero() && MaxRigBarrelBeamDeviationDegrees > 0.f)
			{
				const float DeviationDegrees = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(BarrelFlat, AimFlat), -1.f, 1.f)));
				AimBlend = FMath::SmoothStep(MaxRigBarrelBeamDeviationDegrees / 3.f, MaxRigBarrelBeamDeviationDegrees, DeviationDegrees);
			}
			const FVector BlendedDirection = FMath::Lerp(BarrelDirection, BeamDirection, AimBlend).GetSafeNormal();
			if (!BlendedDirection.IsNearlyZero())
			{
				BeamDirection = BlendedDirection;
			}
		}
	}

	// 레이저는 커서에서 끝난다. 바닥이 아래 탄 채널을 막지 않아, 자르지 않으면 커서를 지나 땅을 뚫고 나갔다. ( KAN-944 )
	// 캐릭터면 그 목표점까지만 뻗는다. 목표점은 카메라→커서 광선 위라 화면상 커서에서 끝난다.
	// 캐릭터가 아니면 커서 광선과 가장 가까운 곳에서 자른다. 커서 광선은 셰이크를 뺀 시점의 것이다.
	float BeamLength = BeamRange;
	if (bHasCurvedTarget)
	{
		// 조준 리그를 쓰는 무기는 커서에서 끊지 않고 일직선으로 쭉(벽까지) 뻗는다(기획). ( 261023 : KAN-1031 )
		if (!(CurvedAimCharacter && CurvedAimCharacter->IsWeaponAimRigDriving()))
		{
			BeamLength = FMath::Min(BeamLength, static_cast<float>(FVector::Dist(BeamStart, CurvedTarget)));
			BeamLength = FMath::Max(BeamLength, 80.f);
		}
	}
	else
	{
		const FVector CursorRayDirection = (CursorHit.TraceEnd - CursorHit.TraceStart).GetSafeNormal();
		float LengthToCursor = 0.f;
		if (!CursorRayDirection.IsNearlyZero()
			&& UMetropiaMathLibrary::ComputeBeamLengthToCursorRay(BeamStart, BeamDirection, CursorHit.TraceStart, CursorRayDirection, LengthToCursor))
		{
			BeamLength = FMath::Min(BeamLength, LengthToCursor);
		}
	}

	FVector BeamEnd = BeamStart + BeamDirection * BeamLength;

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
		// 일부 벽·방벽은 탄 채널을 막지 않아 레이저가 뚫고 나갔다. 눈에 보이는 물체(Visibility)로도 재서 더 가까운 곳에서 멈춘다. ( 261023 : KAN-1031 )
		FHitResult VisibleHit;
		if (World->LineTraceSingleByChannel(VisibleHit, BeamStart, BeamEnd, ECC_Visibility, QueryParams))
		{
			BeamEnd = VisibleHit.ImpactPoint;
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

bool UMetropiaMouseBeam::ComputeInsideNoAimZone(const bool bWasInside, const float CursorDistance, const float MinDistance, const float Hysteresis)
{
	if (MinDistance <= 0.f)
	{
		return false;
	}

	return CursorDistance < (bWasInside ? MinDistance + FMath::Max(Hysteresis, 0.f) : MinDistance);
}

float UMetropiaMouseBeam::ComputeBeamBarrelDeviationDegrees(const FVector& BeamDirection, const FVector& BarrelForward)
{
	const FVector Beam = BeamDirection.GetSafeNormal();
	const FVector Barrel = BarrelForward.GetSafeNormal();
	if (Beam.IsNearlyZero() || Barrel.IsNearlyZero())
	{
		return 0.f;
	}

	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Beam, Barrel), -1.f, 1.f)));
}

bool UMetropiaMouseBeam::ComputeHiddenOffBarrel(
	const bool bWasHidden, const float DeviationDegrees, const float DeltaSeconds, float& InOutOverSeconds,
	const float HideDegrees, const float ShowDegrees, const float HideDelay)
{
	if (HideDegrees <= 0.f)
	{
		InOutOverSeconds = 0.f;
		return false;
	}

	if (bWasHidden)
	{
		// 다시 켤 때는 더 잘 맞아야 한다. 경계에서 깜빡이지 않게 한다.
		const bool bStillHidden = DeviationDegrees > FMath::Min(ShowDegrees, HideDegrees);
		InOutOverSeconds = bStillHidden ? InOutOverSeconds : 0.f;
		return bStillHidden;
	}

	if (DeviationDegrees <= HideDegrees)
	{
		InOutOverSeconds = 0.f;
		return false;
	}

	// 지연이 0이면 넘은 그 프레임에 바로 숨긴다.
	InOutOverSeconds += FMath::Max(DeltaSeconds, 0.f);
	return InOutOverSeconds >= FMath::Max(HideDelay, 0.f);
}

float UMetropiaMouseBeam::ComputeScreenBendDegrees(
	const FVector2D& ScreenMuzzle, const FVector2D& ScreenBarrelTip, const FVector2D& ScreenBeamTip, const float MinPixels)
{
	const FVector2D Barrel = ScreenBarrelTip - ScreenMuzzle;
	const FVector2D Beam = ScreenBeamTip - ScreenMuzzle;
	if (Barrel.Size() < MinPixels || Beam.Size() < MinPixels)
	{
		return -1.f;
	}

	const float Cosine = FVector2D::DotProduct(Barrel.GetSafeNormal(), Beam.GetSafeNormal());
	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Cosine, -1.f, 1.f)));
}

FVector UMetropiaMouseBeam::AlignBarrelYawToBeam(const FVector& BeamDirection, const FVector& BarrelForward)
{
	// 레이저가 수직에 가까우면 yaw가 정해지지 않는다. 그때는 총열을 그대로 둔다.
	if (BeamDirection.IsNearlyZero() || BarrelForward.IsNearlyZero() || FVector(BeamDirection.X, BeamDirection.Y, 0.f).IsNearlyZero())
	{
		return BarrelForward;
	}

	FRotator BarrelRotation = BarrelForward.Rotation();
	BarrelRotation.Yaw = BeamDirection.Rotation().Yaw;
	return BarrelRotation.Vector();
}

float UMetropiaMouseBeam::MeasureVisibleBendDegrees(const FVector& BeamStart, const FVector& BeamDirection, const FVector& BarrelForward) const
{
	// 3D 각도는 늘 같이 본다. 화면에서 한 직선으로 겹쳐 보여도(카메라 쪽을 향함) 실제로 크게 어긋났다면 숨긴다.
	const float WorldBend = ComputeBeamBarrelDeviationDegrees(BeamDirection, BarrelForward);

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const APlayerController* PlayerController = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	if (!PlayerController)
	{
		return WorldBend;
	}

	// 같은 길이(1m)만큼 뻗은 두 끝을 화면에 찍어 총구에서 본 각도를 비교한다. 레이저 길이와 무관하게 "꺾여 보이는 정도"다.
	constexpr float ProbeLength = 100.f;
	FVector2D ScreenMuzzle;
	FVector2D ScreenBarrelTip;
	FVector2D ScreenBeamTip;
	if (!PlayerController->ProjectWorldLocationToScreen(BeamStart, ScreenMuzzle)
		|| !PlayerController->ProjectWorldLocationToScreen(BeamStart + BarrelForward.GetSafeNormal() * ProbeLength, ScreenBarrelTip)
		|| !PlayerController->ProjectWorldLocationToScreen(BeamStart + BeamDirection.GetSafeNormal() * ProbeLength, ScreenBeamTip))
	{
		return WorldBend;
	}

	constexpr float MinPixels = 4.f;
	const float ScreenBend = ComputeScreenBendDegrees(ScreenMuzzle, ScreenBarrelTip, ScreenBeamTip, MinPixels);
	return FMath::Max(ScreenBend, WorldBend);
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
	// 카메라 셰이크를 뺀 시점으로 커서를 읽는다. 사격 셰이크마다 레이저가 튀지 않게 한다. ( KAN-944 )
	FHitResult CursorHit;
	UMetropiaMathLibrary::GetCursorHitWithoutCameraShake(PlayerController, MouseTraceChannel.GetValue(), CursorHit);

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
	if (UMetropiaMathLibrary::DeprojectCursorWithoutCameraShake(PlayerController, MouseWorldLocation, MouseWorldDirection))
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

bool UMetropiaMouseBeam::IsBeamVisible() const
{
	return BeamComponent && BeamComponent->IsActive() && BeamComponent->IsVisible();
}
