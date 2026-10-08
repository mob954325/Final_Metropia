/**
 * @class : 수학과 관련된 스태틱 클래스를 저장하는 클래스
 * @authors : 이창진
*/

#include "MetropiaMathLibrary.h"

#include "Engine/HitResult.h"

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

	// 목표 높이 평면: 지형 적중 시 지표면 기준, 허공 시 캐릭터 기준. 둘 다 +AimHeightOffset.
	const float TargetPlaneZ = (CursorHit.bBlockingHit ? CursorHit.ImpactPoint.Z : CharacterZ) + AimHeightOffset;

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
