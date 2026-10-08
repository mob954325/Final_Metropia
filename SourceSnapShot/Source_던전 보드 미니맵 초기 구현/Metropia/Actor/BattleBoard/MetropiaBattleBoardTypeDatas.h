#pragma once

#include "CoreMinimal.h"

/**
 * @enum 지하철 호선 타입
 * @authors 이성호
 */ 
UENUM(BlueprintType)
enum class EStationLineType : uint8
{
	Green	= 0 UMETA(DisplayName = "Green"),
	Blue	= 1 UMETA(DisplayName = "Blue"),
	Red		= 2 UMETA(DisplayName = "Red"),
	Purple  = 3 UMETA(DisplayName = "Purple"), 
};