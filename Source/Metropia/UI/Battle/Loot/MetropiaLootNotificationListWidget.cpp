#include "MetropiaLootNotificationListWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "MetropiaLootNotificationEntryWidget.h"

void UMetropiaLootNotificationListWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	if (!IsValid(WidgetTree) || IsValid(WidgetTree->RootWidget))
	{
		return;
	}

	ItemList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	WidgetTree->RootWidget = ItemList;
}

void UMetropiaLootNotificationListWidget::AddAcquiredItem(FText Name, int32 Count, UTexture2D* Icon)
{
	if (!IsValid(ItemList) || Count <= 0)
	{
		return;
	}
	UClass* EntryClass = EntryWidgetClass.Get();
	if (!EntryClass)
	{
		EntryClass = LoadClass<UMetropiaLootNotificationEntryWidget>(nullptr,
			TEXT("/Game/Blueprints/UI/Battle/Overlay/WBP_LootNotificationEntry.WBP_LootNotificationEntry_C"));
	}
	UMetropiaLootNotificationEntryWidget* Entry = CreateWidget<UMetropiaLootNotificationEntryWidget>(
		GetOwningPlayer(), EntryClass ? EntryClass : UMetropiaLootNotificationEntryWidget::StaticClass());
	if (!IsValid(Entry))
	{
		return;
	}

	while (Entries.Num() >= MaxEntries)
	{
		UMetropiaLootNotificationEntryWidget* Oldest = Entries[0];
		Entries.RemoveAt(0);
		if (IsValid(Oldest))
		{
			Oldest->OnExpired.RemoveDynamic(this, &ThisClass::HandleEntryExpired);
			Oldest->RemoveFromParent();
		}
	}

	Entry->SetItem(Name, Count, Icon);
	Entry->OnExpired.AddUniqueDynamic(this, &ThisClass::HandleEntryExpired);
	if (UVerticalBoxSlot* EntrySlot = ItemList->AddChildToVerticalBox(Entry))
	{
		EntrySlot->SetPadding(FMargin(0.f, 0.f, 0.f, EntrySpacing));
	}
	Entries.Add(Entry);
	Entry->StartLifetime();
}

void UMetropiaLootNotificationListWidget::HandleEntryExpired(UMetropiaLootNotificationEntryWidget* Entry)
{
	Entries.Remove(Entry);
}

void UMetropiaLootNotificationListWidget::NativeDestruct()
{
	for (UMetropiaLootNotificationEntryWidget* Entry : Entries)
	{
		if (IsValid(Entry))
		{
			Entry->OnExpired.RemoveDynamic(this, &ThisClass::HandleEntryExpired);
		}
	}
	Entries.Empty();
	Super::NativeDestruct();
}
