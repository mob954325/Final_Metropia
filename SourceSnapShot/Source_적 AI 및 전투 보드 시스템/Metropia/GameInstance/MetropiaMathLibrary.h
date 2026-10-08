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
};
