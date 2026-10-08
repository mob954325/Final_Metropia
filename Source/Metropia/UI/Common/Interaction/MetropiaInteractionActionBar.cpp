/*
* [261002] 상호작용 행동 표시 위젯의 C++ 베이스 클래스 추가
* [261002] 대상 이름과 행동 목록 갱신 및 초기화 구현
* @date 2026-10-02
*/

#include "MetropiaInteractionActionBar.h"

#include "CommonListView.h"
#include "Components/TextBlock.h"
#include "MetropiaInteractionEntryData.h"

void UMetropiaInteractionActionBar::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshTargetName();
	RefreshInteractionActions();
}

void UMetropiaInteractionActionBar::SetTargetName(const FText& InTargetName)
{
	CachedTargetName = InTargetName;
	RefreshTargetName();
}

void UMetropiaInteractionActionBar::SetInteractionActions(const TArray<FText>& InActionTexts)
{
	CachedInteractionEntries.Reset(InActionTexts.Num());
	for (const FText& ActionText : InActionTexts)
	{
		UMetropiaInteractionEntryData* EntryData = NewObject<UMetropiaInteractionEntryData>(this);
		EntryData->EntryDisplayName = ActionText;
		CachedInteractionEntries.Add(EntryData);
	}

	RefreshInteractionActions();
}

void UMetropiaInteractionActionBar::SetInteractionData(
	const FText& InTargetName, const TArray<FText>& InActionTexts)
{
	SetTargetName(InTargetName);
	SetInteractionActions(InActionTexts);
}

void UMetropiaInteractionActionBar::ClearInteractionData()
{
	SetInteractionData(FText::GetEmpty(), TArray<FText>());
}

void UMetropiaInteractionActionBar::RefreshTargetName()
{
	if (IsValid(TextBlock_ItemName))
	{
		TextBlock_ItemName->SetText(CachedTargetName);
	}
}

void UMetropiaInteractionActionBar::RefreshInteractionActions()
{
	if (!IsValid(CommonListView_Elements))
	{
		return;
	}

	TArray<UObject*> ListItems;
	ListItems.Reserve(CachedInteractionEntries.Num());
	for (const TObjectPtr<UMetropiaInteractionEntryData>& EntryData : CachedInteractionEntries)
	{
		ListItems.Add(EntryData.Get());
	}

	CommonListView_Elements->SetListItems(ListItems);
}
