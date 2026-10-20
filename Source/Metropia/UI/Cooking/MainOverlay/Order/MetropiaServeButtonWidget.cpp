/*
* [261016] 독립 서빙 버튼의 활성 상태·색상·입력 이벤트와 요리 UI 사운드 구현
* @date 2026-10-16
*/

#include "MetropiaServeButtonWidget.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

void UMetropiaServeButtonWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (IsValid(Button_Serve))
	{
		Button_Serve->OnHovered.AddUniqueDynamic(this, &ThisClass::HandleHovered);
		Button_Serve->OnUnhovered.AddUniqueDynamic(this, &ThisClass::HandleUnhovered);
		Button_Serve->OnPressed.AddUniqueDynamic(this, &ThisClass::PlayPressedSound);
		Button_Serve->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
	}
}

void UMetropiaServeButtonWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	UpdateButtonColor();
}

void UMetropiaServeButtonWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bServeButtonHovered = false;
	SetServeButtonEnabled(bServeButtonEnabled);
}

void UMetropiaServeButtonWidget::SetServeButtonEnabled(bool bEnabled)
{
	bServeButtonEnabled = bEnabled;
	if (!bEnabled)
	{
		bServeButtonHovered = false;
	}
	if (IsValid(Button_Serve))
	{
		Button_Serve->SetIsEnabled(bEnabled);
	}
	UpdateButtonColor();
}

void UMetropiaServeButtonWidget::SetHovered(bool bHovered)
{
	bHovered = bHovered && bServeButtonEnabled && GetIsEnabled();
	if (bServeButtonHovered == bHovered)
	{
		return;
	}
	bServeButtonHovered = bHovered;
	UpdateButtonColor();
	if (bHovered)
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::UI_Hover, FVector::ZeroVector);
	}
}

void UMetropiaServeButtonWidget::PlayPressedSound()
{
	if (GetIsEnabled() && bServeButtonEnabled)
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::UI_Select, FVector::ZeroVector);
	}
}

void UMetropiaServeButtonWidget::UpdateButtonColor()
{
	if (IsValid(Image_OrderButton))
	{
		const FLinearColor Color = !bServeButtonEnabled ? ServeButtonDisabledColor
			: (bServeButtonHovered ? ServeButtonHoveredColor : ServeButtonActiveColor);
		Image_OrderButton->SetColorAndOpacity(Color);
	}
}

void UMetropiaServeButtonWidget::HandleHovered()
{
	SetHovered(true);
}

void UMetropiaServeButtonWidget::HandleUnhovered()
{
	SetHovered(false);
}

void UMetropiaServeButtonWidget::HandleClicked()
{
	if (GetIsEnabled() && bServeButtonEnabled)
	{
		OnServeClicked.Broadcast();
	}
}
