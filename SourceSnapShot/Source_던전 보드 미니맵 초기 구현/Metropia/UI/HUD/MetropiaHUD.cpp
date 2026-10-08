/**
 * @class : 블루프린트로 만들어 관리하기 위한 HUD 클래스
 * @authors : 이창진
*/
// @Update 260512 : 위젯 생성시 소유자를 World에서 PlayerController로 변경

#include "MetropiaHUD.h"

#include "Blueprint/UserWidget.h"

void AMetropiaHUD::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(WidgetOverlayClass))
	{
		WidgetOverlay = CreateWidget(GetOwningPlayerController(), WidgetOverlayClass);
		WidgetOverlay->AddToViewport();
	}
}
