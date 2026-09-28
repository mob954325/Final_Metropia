#include "MetropiaLootNotificationEntryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Animation/WidgetAnimation.h"

void UMetropiaLootNotificationEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::HitTestInvisible);

	if (IsValid(FadeOutAnimation))
	{
		FWidgetAnimationDynamicEvent FinishedEvent;
		FinishedEvent.BindDynamic(this, &ThisClass::HandleFadeAnimationFinished);
		BindToAnimationFinished(FadeOutAnimation, FinishedEvent);
	}

	if (!IsValid(WidgetTree) || IsValid(WidgetTree->RootWidget))
	{
		return;
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	WidgetTree->RootWidget = Row;

	IconBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	IconBox->SetWidthOverride(23.f);
	IconBox->SetHeightOverride(23.f);
	ItemIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	IconBox->AddChild(ItemIcon);
	if (UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(IconBox))
	{
		IconSlot->SetVerticalAlignment(VAlign_Center);
		IconSlot->SetPadding(FMargin(0.f, 0.f, 5.f, 0.f));
	}

	ItemNameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ItemNameText->SetColorAndOpacity(FSlateColor(FLinearColor(0.64f, 0.91f, 1.f, 1.f)));
	FSlateFontInfo NameFont = ItemNameText->GetFont();
	NameFont.Size = 14;
	ItemNameText->SetFont(NameFont);
	ItemNameText->SetShadowOffset(FVector2D(1.f, 1.f));
	ItemNameText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	if (UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(ItemNameText))
	{
		NameSlot->SetVerticalAlignment(VAlign_Center);
	}

	ItemCountText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ItemCountText->SetColorAndOpacity(FSlateColor(FLinearColor(0.64f, 0.91f, 1.f, 1.f)));
	ItemCountText->SetFont(NameFont);
	ItemCountText->SetShadowOffset(FVector2D(1.f, 1.f));
	ItemCountText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	if (UHorizontalBoxSlot* CountSlot = Row->AddChildToHorizontalBox(ItemCountText))
	{
		CountSlot->SetVerticalAlignment(VAlign_Center);
		CountSlot->SetPadding(FMargin(3.f, 0.f, 0.f, 0.f));
	}
}

void UMetropiaLootNotificationEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (AddAnimation)
	{
		PlayAnimation(AddAnimation);
	}
}

void UMetropiaLootNotificationEntryWidget::SetItem(const FText& Name, int32 Count, UTexture2D* Icon)
{
	if (IsValid(ItemNameText))
	{
		ItemNameText->SetText(Name);
	}

	if (IsValid(ItemCountText))
	{
		ItemCountText->SetText(FText::Format(NSLOCTEXT("MetropiaLoot", "PickupCount", "×{0}"), FText::AsNumber(Count)));
	}

	if (IsValid(IconBox))
	{
		IconBox->SetVisibility(IsValid(Icon) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (IsValid(ItemIcon))
	{
		ItemIcon->SetVisibility(IsValid(Icon) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (IsValid(ItemIcon) && IsValid(Icon))
	{
		ItemIcon->SetBrushFromTexture(Icon, true);
	}
}

void UMetropiaLootNotificationEntryWidget::StartLifetime()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(FadeDelayTimer, this, &ThisClass::StartFade, DisplayDuration, false);
	}
}

void UMetropiaLootNotificationEntryWidget::StartFade()
{
	if (IsValid(FadeOutAnimation))
	{
		PlayAnimation(FadeOutAnimation);
		return;
	}

	bFading = true;
	FadeElapsed = 0.f;
}

void UMetropiaLootNotificationEntryWidget::HandleFadeAnimationFinished()
{
	FinishLifetime();
}

void UMetropiaLootNotificationEntryWidget::FinishLifetime()
{
	bFading = false;
	OnExpired.Broadcast(this);
	RemoveFromParent();
}

void UMetropiaLootNotificationEntryWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
}

void UMetropiaLootNotificationEntryWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FadeDelayTimer);
	}
	bFading = false;
	Super::NativeDestruct();
}
