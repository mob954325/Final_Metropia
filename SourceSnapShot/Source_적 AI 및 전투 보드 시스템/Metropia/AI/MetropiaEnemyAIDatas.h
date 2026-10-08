#pragma once

#include "CoreMinimal.h"

/**
 * @brief blackBoard에서 사용할 부등호 타입
 * @authors 이성호
 * @details 해당 enums class를 통해서 보다 직관적으로 크다, 작다를 정의한다.
 */
UENUM(BlueprintType)
enum class EComparisonOperator : uint8
{
	LessThan			= 0 UMETA(DisplayName = "<"),
	GreaterThan			= 1 UMETA(DisplayName = ">"),
	GreaterEqualThan	= 2 UMETA(DisplayName = ">="),
	LessEqualThan		= 3 UMETA(DisplayName = "<=")
};