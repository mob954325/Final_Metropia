/*
* [261021] 주문 상호작용 컨트롤러 지연 생성 및 HUD 종료 시 등록 정리
* @date 2026-10-21
*/

/**
 * @class : 블루프린트로 만들어 관리하기 위한 HUD 클래스
 * @authors : 이창진
*/
// @Update 260512 : 위젯 생성시 소유자를 World에서 PlayerController로 변경

#include "MetropiaHUD.h"

#include "Blueprint/UserWidget.h"
#include "Metropia/UI/Cooking/OrderInteractionController.h"

void AMetropiaHUD::BeginPlay()
{
	Super::BeginPlay();
	GetOrderInteractionController();

	if (IsValid(WidgetOverlayClass))
	{
		WidgetOverlay = CreateWidget(GetOwningPlayerController(), WidgetOverlayClass);
		WidgetOverlay->AddToViewport();
	}
}

UOrderInteractionController* AMetropiaHUD::GetOrderInteractionController()
{
	if (!IsValid(OrderInteractionController) && !IsActorBeingDestroyed())
	{
		OrderInteractionController = NewObject<UOrderInteractionController>(this);
	}
	return OrderInteractionController;
}

void AMetropiaHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(OrderInteractionController))
	{
		OrderInteractionController->Reset();
	}
	OrderInteractionController = nullptr;
	Super::EndPlay(EndPlayReason);
}
