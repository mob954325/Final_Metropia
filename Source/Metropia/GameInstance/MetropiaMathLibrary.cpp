/**
 * @class : 수학과 관련된 스태틱 클래스를 저장하는 클래스
 * @authors : 이창진
*/

#include "MetropiaMathLibrary.h"

#include "Engine/GameViewportClient.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Player/MetropiaPlayerCameraManager.h"
#include "HAL/IConsoleManager.h"
#include "SceneView.h"

static TAutoConsoleVariable<int32> CVarMetropiaPlayerOptimizations(
	TEXT("Metropia.Perf.PlayerOptimizations"),
	1,
	TEXT("0이면 2026-10-16 플레이어 게임 스레드 최적화를 끈다(커서 트레이스 캐시, 스태미나 같은 값 쓰기, 꺼진 빔 틱). 성능 비교용."));

bool UMetropiaMathLibrary::ArePlayerOptimizationsEnabled()
{
	return CVarMetropiaPlayerOptimizations.GetValueOnGameThread() != 0;
}

bool UMetropiaMathLibrary::DeprojectCursorWithoutCameraShake(const APlayerController* PlayerController, FVector& OutOrigin, FVector& OutDirection)
{
	OutOrigin = FVector::ZeroVector;
	OutDirection = FVector::ZeroVector;
	if (!PlayerController)
	{
		return false;
	}

	const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	const AMetropiaPlayerCameraManager* CameraManager = Cast<AMetropiaPlayerCameraManager>(PlayerController->PlayerCameraManager);
	FViewport* Viewport = LocalPlayer && LocalPlayer->ViewportClient ? LocalPlayer->ViewportClient->Viewport : nullptr;
	float MouseX = 0.f;
	float MouseY = 0.f;
	FSceneViewProjectionData ProjectionData;
	if (!Viewport || !CameraManager || !CameraManager->HasUnmodifiedPOV()
		|| !PlayerController->GetMousePosition(MouseX, MouseY)
		|| !LocalPlayer->GetProjectionData(Viewport, ProjectionData))
	{
		return PlayerController->DeprojectMousePositionToWorld(OutOrigin, OutDirection);
	}

	// 뷰포트 영역은 GetProjectionData가 잡은 그대로 두고, 시점과 투영만 셰이크 전 값으로 다시 만든다.
	// 아래 순서는 ULocalPlayer::GetProjectionData와 같다.
	FMinimalViewInfo ViewInfo = CameraManager->GetUnmodifiedPOV();
	ProjectionData.ViewOrigin = ViewInfo.Location;
	ProjectionData.ViewRotationMatrix = FInverseRotationMatrix(ViewInfo.Rotation) * FMatrix(
		FPlane(0, 0, 1, 0),
		FPlane(1, 0, 0, 0),
		FPlane(0, 1, 0, 0),
		FPlane(0, 0, 0, 1));
	FMinimalViewInfo::CalculateProjectionMatrixGivenView(ViewInfo, LocalPlayer->AspectRatioAxisConstraint, Viewport, ProjectionData);

	FSceneView::DeprojectScreenToWorld(
		FVector2D(MouseX, MouseY),
		ProjectionData.GetConstrainedViewRect(),
		ProjectionData.ComputeViewProjectionMatrix().InverseFast(),
		OutOrigin,
		OutDirection);
	return true;
}

bool UMetropiaMathLibrary::GetCursorHitWithoutCameraShake(const APlayerController* PlayerController, ECollisionChannel TraceChannel, FHitResult& OutHit)
{
	OutHit = FHitResult();
	const UWorld* World = PlayerController ? PlayerController->GetWorld() : nullptr;
	FVector RayOrigin;
	FVector RayDirection;
	if (!World || !DeprojectCursorWithoutCameraShake(PlayerController, RayOrigin, RayDirection))
	{
		return false;
	}

	FMetropiaCursorTraceKey Request;
	Request.Frame = GFrameCounter;
	Request.Channel = TraceChannel;
	Request.RayOrigin = RayOrigin;
	Request.RayDirection = RayDirection;
	Request.TraceDistance = PlayerController->HitResultTraceDistance;

	// 조준 중 몸통 회전/레이저/상체 각도가 같은 프레임에 같은 커서를 각자 다시 쏜다(~11번). 같은 광선이면 처음 결과를 쓴다. ( 261016 )
	// 게임 스레드에서만 쓴다. 캐시가 정적이라 다른 스레드에서 건드리면 안 된다.
	struct FCachedCursorTrace
	{
		TWeakObjectPtr<const APlayerController> PlayerController;
		FMetropiaCursorTraceKey Key;
		FHitResult Hit;
	};
	static TArray<FCachedCursorTrace, TInlineAllocator<4>> CachedTraces;
	const bool bUseCache = IsInGameThread() && ArePlayerOptimizationsEnabled();
	if (bUseCache)
	{
		CachedTraces.RemoveAll([](const FCachedCursorTrace& Entry) { return Entry.Key.Frame != GFrameCounter; });
		for (const FCachedCursorTrace& Entry : CachedTraces)
		{
			const UPrimitiveComponent* HitComponent = Entry.Hit.GetComponent();
			if (Entry.PlayerController.Get() == PlayerController && HitComponent
				&& CanReuseCursorTrace(Entry.Key, Request, HitComponent->GetComponentTransform()))
			{
				OutHit = Entry.Hit;
				return true;
			}
		}
	}

	// APlayerController::GetHitResultAtScreenPosition과 같은 거리/파라미터로 잰다.
	const FVector RayEnd = RayOrigin + RayDirection * PlayerController->HitResultTraceDistance;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ClickableTrace), true);
	const bool bHit = World->LineTraceSingleByChannel(OutHit, RayOrigin, RayEnd, TraceChannel, QueryParams);

	// 못 맞혀도 광선은 남겨 둔다. 허공 조준이 TraceStart/TraceEnd로 평면 교차를 하기 때문이다.
	OutHit.TraceStart = RayOrigin;
	OutHit.TraceEnd = RayEnd;

	if (bUseCache && bHit && OutHit.GetComponent())
	{
		FCachedCursorTrace& Entry = CachedTraces.AddDefaulted_GetRef();
		Entry.PlayerController = PlayerController;
		Entry.Key = Request;
		Entry.Key.bHit = true;
		Entry.Key.HitComponentTransform = OutHit.GetComponent()->GetComponentTransform();
		Entry.Hit = OutHit;
	}
	return bHit;
}

bool UMetropiaMathLibrary::CanReuseCursorTrace(
	const FMetropiaCursorTraceKey& Cached, const FMetropiaCursorTraceKey& Request, const FTransform& CurrentHitComponentTransform)
{
	// 근사로 재사용하면 조준점이 달라진다. 전부 정확히 같아야 한다.
	return Cached.bHit
		&& Cached.Frame == Request.Frame
		&& Cached.Channel == Request.Channel
		&& Cached.RayOrigin == Request.RayOrigin
		&& Cached.RayDirection == Request.RayDirection
		&& Cached.TraceDistance == Request.TraceDistance
		&& Cached.HitComponentTransform.Equals(CurrentHitComponentTransform, 0.f);
}

/**
 * @brief : 목표 위치를 바라보는 Yaw 회전값을 만듭니다
 * @details :
 *			캐릭터가 위나 아래로 기울지 않도록 Pitch와 Roll은 0으로 고정합니다
 *			Z축 높이는 무시해서 캐릭터가 위아래로 기울지 않게 합니다
 */
bool UMetropiaMathLibrary::TryMakeFacingRotation(const FVector& SourceLocation, const FVector& TargetLocation, FRotator& OutRotation)
{
	FVector Direction = TargetLocation - SourceLocation;
	Direction.Z = 0.f;
	if (Direction.IsNearlyZero())
	{
		return false;
	}

	OutRotation = Direction.Rotation();
	OutRotation.Pitch = 0.f;
	OutRotation.Roll = 0.f;
	return true;
}

/* @Briefs 지형의 높낮이와 허공 조준 예외를 모두 처리하는 하이브리드 조준점 계산 함수입니다.
 * @Details 조준점을 항상 카메라→커서 광선 위에 두어, AimHeightOffset 값과 무관하게 화면상 커서를 지나가게 한다.
 *          목표 높이 평면(지형 적중 시 지표면, 허공 시 캐릭터 기준 + AimHeightOffset)에 커서 광선을 교차시켜 조준점을 구한다.
 *          Z만 더하면 점이 커서 광선을 벗어나 화면상 커서에서 어긋나므로, 두 경우 모두 광선-평면 교차를 사용한다.
 *          광선의 출처/방향은 카메라가 아니라 HitResult의 TraceStart/TraceEnd(디프로젝션된 커서 광선)를 사용해
 *          서버에서도 카메라 접근 없이 동일하게 계산된다. 총알/레이저/회전이 모두 이 함수를 호출해 조준점을 공유한다. */
FVector UMetropiaMathLibrary::CalculateHybridAimPosition(const FHitResult& CursorHit, float CharacterZ, float AimHeightOffset)
{
	// 커서 광선: 카메라 forward가 아니라 커서를 통과하는 실제 디프로젝션 광선(원근 시차 보정에 정확)
	const FVector RayOrigin = CursorHit.TraceStart;
	const FVector RayDirection = (CursorHit.TraceEnd - CursorHit.TraceStart).GetSafeNormal();

	// 목표 높이 평면: 바닥 적중 시 지표면 기준, 벽/허공 시 캐릭터 기준. 둘 다 +AimHeightOffset.
	//
	// 벽을 맞았을 때 그 높이를 평면으로 삼으면 안 된다. 벽은 높으므로 평면 Z가 크게 올라가고,
	// 커서가 바닥과 벽 경계를 넘나들 때마다 조준점이 XY로 수백 cm씩 점프한다. 이 조준점은
	// 레이저·탄·몸통 회전이 공유하므로 셋이 한꺼번에 떨린다.
	// 누운 면(바닥·계단참)일 때만 그 높이를 쓰고, 선 면(벽)은 캐릭터 높이로 되돌린다.
	// 0.7은 UE의 기본 걷기 가능 경사(약 44.8도, cos≈0.71)와 같은 기준이다.
	constexpr float FloorNormalZThreshold = 0.7f;
	const bool bHitFloorLikeSurface = CursorHit.bBlockingHit && CursorHit.ImpactNormal.Z >= FloorNormalZThreshold;

	const float TargetPlaneZ = (bHitFloorLikeSurface ? CursorHit.ImpactPoint.Z : CharacterZ) + AimHeightOffset;

	// 광선이 평면과 거의 평행하면(0 나누기 방지) 앞쪽 먼 지점을 임시 조준점으로 반환
	if (FMath::IsNearlyZero(RayDirection.Z))
	{
		return RayOrigin + RayDirection * 10000.f;
	}

	// 커서 광선을 목표 높이 평면에 교차 → 조준점이 항상 커서 광선 위에 위치(=화면상 커서 아래)
	const float DistanceToPlane = (TargetPlaneZ - RayOrigin.Z) / RayDirection.Z;
	FVector FinalAimPosition = RayOrigin + RayDirection * DistanceToPlane;
	FinalAimPosition.Z = TargetPlaneZ; // 부동소수 오차 방지
	return FinalAimPosition;
}

float UMetropiaMathLibrary::PitchToward(const FVector& From, const FVector& To)
{
	return FMath::RadiansToDegrees(FMath::Atan2(To.Z - From.Z, FVector::Dist2D(From, To)));
}

bool UMetropiaMathLibrary::FindPointOnSegmentAtPitch(
	const FVector& From, const FVector& LowPoint, const FVector& HighPoint, const float PitchDegrees, FVector& OutPoint)
{
	if (PitchDegrees <= PitchToward(From, LowPoint))
	{
		OutPoint = LowPoint;
		return false;
	}
	if (PitchDegrees >= PitchToward(From, HighPoint))
	{
		OutPoint = HighPoint;
		return false;
	}

	// 이분법. 24번이면 수 m 선분에서도 오차가 마이크로미터 단위다.
	float Low = 0.f;
	float High = 1.f;
	for (int32 Iteration = 0; Iteration < 24; ++Iteration)
	{
		const float Mid = 0.5f * (Low + High);
		if (PitchToward(From, FMath::Lerp(LowPoint, HighPoint, Mid)) < PitchDegrees)
		{
			Low = Mid;
		}
		else
		{
			High = Mid;
		}
	}

	OutPoint = FMath::Lerp(LowPoint, HighPoint, 0.5f * (Low + High));
	return true;
}

bool UMetropiaMathLibrary::ComputeBeamLengthToCursorRay(
	const FVector& BeamStart, const FVector& BeamDirection,
	const FVector& CursorRayStart, const FVector& CursorRayDirection,
	float& OutLength)
{
	OutLength = 0.f;

	// 두 직선 사이 최근접점. 방향이 정규화돼 있으므로 a = c = 1이다.
	const float B = FVector::DotProduct(BeamDirection, CursorRayDirection);
	const float Denominator = 1.f - B * B;
	if (Denominator < KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const FVector StartOffset = BeamStart - CursorRayStart;
	const float D = FVector::DotProduct(BeamDirection, StartOffset);
	const float E = FVector::DotProduct(CursorRayDirection, StartOffset);
	const float BeamLength = (B * E - D) / Denominator;
	if (BeamLength <= 0.f)
	{
		return false;
	}

	OutLength = BeamLength;
	return true;
}

float UMetropiaMathLibrary::ComputeCloseAimBlendAlpha(const float CenterDistance, const float CloseRadius, const float BlendRatio)
{
	if (CloseRadius <= 0.f || CenterDistance >= CloseRadius)
	{
		return 1.f;
	}

	const float BlendBand = CloseRadius * FMath::Clamp(BlendRatio, 0.f, 1.f);
	if (BlendBand <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}

	return FMath::SmoothStep(0.f, 1.f, FMath::Clamp((CenterDistance - (CloseRadius - BlendBand)) / BlendBand, 0.f, 1.f));
}

FVector UMetropiaMathLibrary::ResolveMuzzleAimTarget(
	const FVector& AimPoint,
	const FVector& MuzzleLocation,
	const FVector& CharacterLocation,
	const FVector& FallbackDirection,
	float CloseRadius,
	float BlendRatio,
	const FVector* CursorPoint)
{
	const FVector CenterToAim(AimPoint.X - CharacterLocation.X, AimPoint.Y - CharacterLocation.Y, 0.f);
	const float BlendAlpha = ComputeCloseAimBlendAlpha(CenterToAim.Size(), CloseRadius, BlendRatio);
	if (BlendAlpha >= 1.f)
	{
		return AimPoint;
	}

	// 커서가 가리키는 지점을 그대로 겨눈다. 총구는 바닥보다 한참 위라 이 방향은 0이 되지 않고,
	// 커서가 움직이면 끊김 없이 따라간다. 커서가 총구 바로 밑이면 거의 수직으로 내리꽂는다. ( KAN-944 )
	FVector CloseDirection = CursorPoint ? (*CursorPoint - MuzzleLocation).GetSafeNormal() : FVector::ZeroVector;
	if (CloseDirection.IsNearlyZero())
	{
		// 커서 지점이 없으면 예전 규칙: 캐릭터 중심→커서 방향으로 총구 높이 수평.
		// 캐릭터 한가운데를 찍어 방향이 없으면 지금 보는 쪽을 쓴다.
		CloseDirection = CenterToAim.GetSafeNormal();
		if (CloseDirection.IsNearlyZero())
		{
			CloseDirection = FVector(FallbackDirection.X, FallbackDirection.Y, 0.f).GetSafeNormal();
			if (CloseDirection.IsNearlyZero())
			{
				CloseDirection = FVector::ForwardVector;
			}
		}
	}

	// 반경 안쪽 가장자리 띠에서는 근접 방향과 실제 조준 방향을 섞는다. ( KAN-944 )
	// 경계에서 한 번에 바꾸면 레이저/탄이 툭 꺾였다. 경계에서 가중치가 1이 되어 바깥 규칙(조준점 그대로)과 이어진다.
	if (BlendAlpha <= 0.f)
	{
		return MuzzleLocation + CloseDirection * CloseAimFarDistance;
	}

	const FVector AimDirection = (AimPoint - MuzzleLocation).GetSafeNormal();
	const FVector BlendedDirection = FMath::Lerp(CloseDirection, AimDirection, BlendAlpha).GetSafeNormal();
	return MuzzleLocation + (BlendedDirection.IsNearlyZero() ? CloseDirection : BlendedDirection) * CloseAimFarDistance;
}
