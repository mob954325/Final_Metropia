/*
* [261006] 리스트 아이템 데이터를 받아 제목/목표/카운트 텍스트 표시
* [261006] 퀘스트 완료 시 색상 비활성화, Image_Check 표시, Image_Icon 숨김 처리
* [261013] 설명 텍스트 표시 및 완료 상태 색상 적용
* [261015] COUNT에서만 수량 표시 및 재사용 항목의 Visibility 복원
* [261015] ITEM_COUNT·KILL_COUNT에서 수량 표시
*/
// @date 2026-10-06
// @date 2026-10-13
// @date 2026-10-15
#include "MetropiaQuestEntryWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "MetropiaQuestEntryData.h"

void UMetropiaQuestEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	const UMetropiaQuestEntryData* EntryData = Cast<UMetropiaQuestEntryData>(ListItemObject);
	if (!IsValid(EntryData))
	{
		return;
	}

	Text_Title->SetText(EntryData->Title);
	Text_Description->SetText(EntryData->Description);
	Text_Objective->SetText(EntryData->Objective);
	const bool bShowCount = EntryData->CompleteType == EMetropiaQuestCompleteType::ITEM_COUNT ||
		EntryData->CompleteType == EMetropiaQuestCompleteType::KILL_COUNT;
	Text_Count->SetVisibility(bShowCount ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bShowCount)
	{
		Text_Count->SetText(FText::Format(NSLOCTEXT("MetropiaQuest", "QuestCount", "( {0} / {1} )"), EntryData->CurrentCount, EntryData->Count));
	}

	ApplyCompletionState(EntryData->bCompleted);
}

void UMetropiaQuestEntryWidget::ApplyCompletionState(bool bCompleted)
{
	const FLinearColor& StateColor = bCompleted ? InactiveColor : ActiveColor;

	const FSlateColor TextColor(StateColor);
	Text_Title->SetColorAndOpacity(TextColor);
	Text_Description->SetColorAndOpacity(TextColor);
	Text_Objective->SetColorAndOpacity(TextColor);
	Text_Count->SetColorAndOpacity(TextColor);
	Image_Icon->SetColorAndOpacity(StateColor);

	Image_Icon->SetVisibility(bCompleted ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
	Image_Check->SetVisibility(bCompleted ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
}
