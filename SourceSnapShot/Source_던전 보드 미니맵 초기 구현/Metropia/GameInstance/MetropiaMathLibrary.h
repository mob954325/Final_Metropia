/**
 * @class : 수학과 관련된 스태틱 클래스를 저장하는 클래스
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaMathLibrary.generated.h"

UCLASS()
class METROPIA_API UMetropiaMathLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// 목표 위치를 바라보는 회전값을 계산합니다
	static bool TryMakeFacingRotation(const FVector& SourceLocation, const FVector& TargetLocation, FRotator& OutRotation);
};
