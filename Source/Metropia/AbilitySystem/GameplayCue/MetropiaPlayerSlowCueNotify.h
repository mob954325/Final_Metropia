#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Looping.h"
#include "MetropiaPlayerSlowCueNotify.generated.h"

/** Persistent Slow feedback. The GE owns the lifetime; the engine manages pooled FX. */
UCLASS()
class METROPIA_API AMetropiaPlayerSlowCueNotify : public AGameplayCueNotify_Looping
{
	GENERATED_BODY()

public:
	AMetropiaPlayerSlowCueNotify();

protected:
	virtual bool WhileActive_Implementation(AActor* Target, const FGameplayCueParameters& Parameters) override;

	UPROPERTY(EditDefaultsOnly, Category = "Metropia|Slow FX", meta = (ClampMin = "0.0"))
	float FootHeightOffset = 6.f;
};
