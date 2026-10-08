/**
 * @class : 수학과 관련된 스태틱 클래스를 저장하는 클래스
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaMathLibrary.generated.h"

struct FHitResult;

UCLASS()
class METROPIA_API UMetropiaMathLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// 조준점을 지표면/캐릭터 기준에서 얼마나 위(가슴 높이)로 올릴지의 게임 공통 기본값.
	// 총알/레이저/캐릭터 회전이 같은 조준점을 쓰도록 하는 단일 기준값. 값을 바꾸면 세 시스템이 함께 따라온다.
	static constexpr float DefaultAimHeightOffset = 100.f;

	// 목표 위치를 바라보는 회전값을 계산합니다
	static bool TryMakeFacingRotation(const FVector& SourceLocation, const FVector& TargetLocation, FRotator& OutRotation);

	// 지형 높낮이 + 허공 조준을 모두 처리하는 하이브리드 조준점 계산.
	// 조준점을 항상 카메라→커서 광선 위에 두어(높이 평면과 교차) 총알/레이저/회전이 동일 지점을 공유하게 한다.
	static FVector CalculateHybridAimPosition(const FHitResult& CursorHit, float CharacterZ, float AimHeightOffset = DefaultAimHeightOffset);

	// 커서가 캐릭터 중심에서 이 반경(cm) 안이면 조준점을 쓰지 않고 방향만 쓴다. ( 260930 : KAN-825 )
	// 실제 값은 캐릭터 BP의 CloseAimRadius(Combat|Aim)에서 조절한다. 이건 그 기본값이다.
	static constexpr float DefaultCloseAimRadius = 150.f;

	// 가까운 조준일 때 총구에서 수평으로 뻗을 거리(cm). 충분히 멀기만 하면 된다.
	static constexpr float CloseAimFarDistance = 5000.f;

	/**
	 * 총구에서 나가는 탄/레이저가 겨눌 지점. ( KAN-825 )
	 *
	 * 커서가 캐릭터 가까이(반경 안)면 조준점이 총구 뒤나 발밑 쪽에 잡혀,
	 * 총구→조준점이 뒤로 꺾이거나(탄이 뒤로 나감) 바닥으로 수직에 가깝게 꺾였다(레이저가 아래로 떨어짐).
	 * 그래서 반경 안에서는 조준점 위치를 버리고, 캐릭터 중심→커서 방향으로 총구 높이에서 수평으로 쭉 뻗는다.
	 * 방향을 총구가 아니라 캐릭터 중심에서 잡는 이유는, 중심은 몸이 돌아도 안 움직여 떨리지 않기 때문이다.
	 * 반경 밖은 넣은 조준점을 그대로 돌려준다(레이저가 커서를 지난다).
	 *
	 * @param FallbackDirection 커서가 캐릭터 중심과 겹쳐 방향을 못 정할 때 쓸 방향(보통 캐릭터 정면)
	 */
	static FVector ResolveMuzzleAimTarget(
		const FVector& AimPoint,
		const FVector& MuzzleLocation,
		const FVector& CharacterLocation,
		const FVector& FallbackDirection,
		float CloseRadius = DefaultCloseAimRadius);
};
