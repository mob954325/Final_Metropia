#include "MetropiaStationName.h"

#include "Components/TextBlock.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"

void UMetropiaStationName::SetCurrText(const FText& Text)
{
	SetText(TextBlock_CurrName, Text);
}

void UMetropiaStationName::SetPrevText(const FText& Text)
{
	SetText(TextBlock_PrevName, Text);
}

void UMetropiaStationName::SetNextText(const FText& Text)
{
	SetText(TextBlock_NextName, Text);
}

void UMetropiaStationName::SetText(UTextBlock* TextWidget, const FText& Text)
{
	if (TextWidget)
	{
		TextWidget->SetText(Text);
	}
	else
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("SetText::텍스트블록이 존재하지않음!!"));
	}
}
