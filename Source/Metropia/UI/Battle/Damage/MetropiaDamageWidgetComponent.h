#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "MetropiaDamageWidgetComponent.generated.h"

// Applies damage-number bounds after the engine projects the world anchor.
UCLASS()
class METROPIA_API UMetropiaDamageWidgetComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	virtual FVector2D ModifyProjectedLocalPosition(const FGeometry& ViewportGeometry, const FVector2D& LocalPosition) override;
};
