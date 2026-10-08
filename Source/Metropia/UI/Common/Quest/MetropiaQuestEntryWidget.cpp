/*
* [261006] 리스트 아이템 데이터를 받아 제목/목표/카운트 텍스트 표시
* [261006] 퀘스트 완료 시 색상 비활성화, Image_Check 표시, Image_Icon 숨김 처리
*/
// @date 2026-10-06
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
	Text_Objective->SetText(EntryData->Objective);
	Text_Count->SetText(FText::Format(NSLOCTEXT("MetropiaQuest", "QuestCount", "( {0} / {1} )"), EntryData->CurrentCount, EntryData->TargetCount));

	ApplyCompletionState(EntryData->CurrentCount >= EntryData->TargetCount);
}

void UMetropiaQuestEntryWidget::ApplyCompletionState(bool bCompleted)
{
	const FLinearColor& StateColor = bCompleted ? InactiveColor : ActiveColor;

	const FSlateColor TextColor(StateColor);
	Text_Title->SetColorAndOpacity(TextColor);
	Text_Objective->SetColorAndOpacity(TextColor);
	Text_Count->SetColorAndOpacity(TextColor);
	Image_Icon->SetColorAndOpacity(StateColor);

	Image_Icon->SetVisibility(bCompleted ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
	Image_Check->SetVisibility(bCompleted ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
}
