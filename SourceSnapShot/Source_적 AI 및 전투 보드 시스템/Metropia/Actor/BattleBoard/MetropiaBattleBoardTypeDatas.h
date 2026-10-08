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

/**
 * @enum 지하철의 현재 상태
 * @authors 이성호
 * @details 지하철의 현재 상태를 표현한다.
 * 
 *			. 만약 8개보다 많은 표현이 요구되는 경우 
 *		      상태를 더 상세하게 분리한다.
 */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EPlatformStateType : uint8
{
	None      = 0       UMETA(DisplayName = "None"),		// 아무것도 없음
	Magnetic  = 1 << 0  UMETA(DisplayName = "Magnetic"),	// 자기장
	Locked    = 1 << 1  UMETA(DisplayName = "Locked"),		// 잠김
};

ENUM_CLASS_FLAGS(EPlatformStateType)