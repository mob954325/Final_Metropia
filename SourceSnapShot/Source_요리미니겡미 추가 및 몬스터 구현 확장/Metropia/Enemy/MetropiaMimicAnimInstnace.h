#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyBaseAnimInstnace.h"
#include "MetropiaMimicAnimInstnace.generated.h"

/**
 * 
 */
UCLASS()
class METROPIA_API UMetropiaMimicAnimInstnace : public UMetropiaEnemyBaseAnimInstnace
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat|Mimic")
	bool bIsAwake = false;
	
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
};
