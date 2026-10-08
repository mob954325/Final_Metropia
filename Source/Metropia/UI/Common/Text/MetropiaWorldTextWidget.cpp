#include "MetropiaWorldTextWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

FText UMetropiaWorldTextWidget::GetText() const
{
	return Text;
}

void UMetropiaWorldTextWidget::SetText(const FText& InText)
{
	// 위젯이 생성되기 전에 지정한 텍스트도 보관한다.
	Text = InText;
	if (IsValid(LabelText))
	{
		LabelText->SetText(Text);
	}
}

TSharedRef<SWidget> UMetropiaWorldTextWidget::RebuildWidget()
{
	if (!IsValid(WidgetTree))
	{
		Initialize();
	}

	// 별도의 위젯 블루프린트 없이도 배경과 텍스트 두 개로 표시한다.
	if (IsValid(WidgetTree) && !IsValid(WidgetTree->RootWidget))
	{
		BackgroundBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BackgroundBorder"));
		BackgroundBorder->SetBrush(FSlateColorBrush(FLinearColor::Black));
		BackgroundBorder->SetPadding(FMargin(12.0f, 6.0f));
		BackgroundBorder->SetHorizontalAlignment(HAlign_Center);
		BackgroundBorder->SetVerticalAlignment(VAlign_Center);
		WidgetTree->RootWidget = BackgroundBorder;

		LabelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LabelText"));
		LabelText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		LabelText->SetJustification(ETextJustify::Center);
		LabelText->SetText(Text);
		BackgroundBorder->SetContent(LabelText);
	}

	return Super::RebuildWidget();
}

void UMetropiaWorldTextWidget::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	if (IsValid(BackgroundBorder))
	{
		BackgroundBorder->SetBrush(FSlateColorBrush(FLinearColor::Black));
	}
	if (IsValid(LabelText))
	{
		LabelText->SetText(Text);
	}
}
