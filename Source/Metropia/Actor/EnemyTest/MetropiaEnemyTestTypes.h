#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyTestTypes.generated.h"

UENUM(BlueprintType)
enum class EMetropiaEnemyTestType : uint8
{
	Bat,
	Bee,
	Ghost,
	Mimic,
	Mushroom,
	Pumpkin,
	Spider,
	WildBoar,
	WildBoar_Bloom UMETA(DisplayName = "WildBoar_Bloom")
};
