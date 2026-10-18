/*
* [261006] 퀘스트 목록 엔트리 위젯 베이스 클래스 추가 (IUserObjectListEntry 구현)
* [261006] 리스트 아이템 데이터를 받아 제목/목표/카운트 텍스트 표시
* [261006] 퀘스트 완료 시 색상 비활성화, Image_Check 표시, Image_Icon 숨김 처리
* [261013] Text_Description 바인딩 추가 및 설명/목표 문구 분리 표시
*/
// @date 2026-10-06
// @date 2026-10-13
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaQuestEntryWidget.generated.h"

class UImage;
class UTextBlock;

/**
 * @brief 퀘스트 목록(ListView)에 들어가는 엔트리 위젯의 베이스 클래스
 * @details ListView의 EntryWidgetClass로 쓰려면 IUserObjectListEntry 구현이 필요하다.
 *			WBP_QuestEntryWidget의 부모 클래스로 지정한다.
 *			아이템(UMetropiaQuestEntryData)의 제목, 목표 내용, "( 현재 / 목표 )" 카운트를 텍스트로 표시한다.
 *			퀘스트 설명은 Text_Description에, 목표 표시 문구는 Text_Objective에 각각 표시한다.
 *			퀘스트가 완료(현재 카운트 >= 목표 카운트)되면 텍스트와 Image_Icon을 비활성 색상으로 바꾸고,
 *			Image_Check를 Visible, Image_Icon을 Hidden으로 바꾼다. 미완료면 활성 색상, Image_Check Hidden, Image_Icon Visible이다.
 */
UCLASS()
class METROPIA_API UMetropiaQuestEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

protected:
	// IUserObjectListEntry 인터페이스
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

	// 퀘스트 제목
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Title;

	// 퀘스트 설명
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Description;

	// 퀘스트 목표 내용
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Objective;

	// "( 현재 / 목표 )" 달성 카운트
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Count;

	// 퀘스트 종류 아이콘. 미완료일 때만 보인다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_Icon;

	// 완료 표시 체크 이미지. 완료일 때만 보인다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Image_Check;

	// 미완료(진행 중)일 때 텍스트와 아이콘에 적용하는 색상
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	FLinearColor ActiveColor = FLinearColor::White;

	// 완료됐을 때 텍스트와 아이콘에 적용하는 색상
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry")
	FLinearColor InactiveColor = FLinearColor(0.4f, 0.4f, 0.4f, 1.0f);

private:
	// 완료 여부에 따라 색상과 Icon/Check 표시를 일괄 적용한다. 풀링된 엔트리가 재사용되므로 매번 양쪽 상태를 모두 설정한다.
	void ApplyCompletionState(bool bCompleted);
};
