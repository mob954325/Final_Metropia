/**
 * @class : 블루프린트로 만들어 관리하기 위한 HUD 클래스
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MetropiaHUD.generated.h"

class UUserWidget;

UCLASS()
class METROPIA_API AMetropiaHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere)
	TSubclassOf<UUserWidget> WidgetOverlayClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> WidgetOverlay;


};
