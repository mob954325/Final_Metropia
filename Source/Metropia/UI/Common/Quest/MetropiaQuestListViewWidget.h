/*
* [261006] 퀘스트 목록 위젯 베이스 클래스 추가 (ListView_Quest 바인딩)
* [261006] 퀘스트 서브시스템 OnQuestUpdated에 바인딩해 변경 시에만 목록 갱신
* [261015] 현재 레벨 종류와 DT DisplayLevel이 일치하는 퀘스트만 표시
*/
// @date 2026-10-06
// @date 2026-10-15
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Metropia/Quest/MetropiaQuestTypes.h"
#include "MetropiaQuestListViewWidget.generated.h"

class UListView;
class UMetropiaQuestSubsystem;

/**
 * @brief 퀘스트 엔트리를 세로로 나열하는 ListView를 가진 위젯의 베이스 클래스
 * @details WBP_QuestListViewWidget의 부모 클래스로 지정한다. ListView의 이름은 ListView_Quest여야 한다.
 *			생성될 때 한 번 목록을 그리고, 이후에는 퀘스트 서브시스템의 OnQuestUpdated가 올 때만 다시 그린다.
 *			(Tick을 쓰지 않는다)
 */
UCLASS()
class METROPIA_API UMetropiaQuestListViewWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 퀘스트 엔트리를 담는 세로 ListView
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UListView> ListView_Quest;

private:
	// 서브시스템의 진행 중 퀘스트로 ListView 아이템을 다시 만든다.
	UFUNCTION()
	void RefreshQuestList();

	// 현재 GameMode 종류로 Dungeon/Cooking을 구분한다. 다른 레벨이면 거짓.
	bool TryGetCurrentDisplayLevel(EMetropiaQuestDisplayLevel& OutLevel) const;

	TWeakObjectPtr<UMetropiaQuestSubsystem> QuestSubsystem;
};
