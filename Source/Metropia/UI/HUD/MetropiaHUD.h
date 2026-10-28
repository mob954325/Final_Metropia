/*
* [261021] 주문 상호작용 UObject를 HUD 수명에 맞춰 소유
* @date 2026-10-21
*/

/**
 * @class : 블루프린트로 만들어 관리하기 위한 HUD 클래스
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MetropiaHUD.generated.h"

class UUserWidget;
class UOrderInteractionController;

UCLASS()
class METROPIA_API AMetropiaHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	UOrderInteractionController* GetOrderInteractionController();

	UPROPERTY(EditAnywhere)
	TSubclassOf<UUserWidget> WidgetOverlayClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> WidgetOverlay;

private:
	UPROPERTY(Transient)
	TObjectPtr<UOrderInteractionController> OrderInteractionController;

};
