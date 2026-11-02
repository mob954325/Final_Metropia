/*
* [261030] Details에서 지정한 아이템 태그로 전리품 그리드 필터링
* @date 2026-10-30
* [260930] 계속하기 버튼(WBP_Button_Return) 클릭 시 ContinueLevel로 이동
* [261001] 전리품 그리드(WBP_Grid_Loot) 바인딩 추가
* [261002] 탐험 경로 이미지를 영상 위젯(Image_PathHistory)으로 교체, 영상 에셋 참조 추가
* [261002] 영상 에셋 참조를 CombatSystemWidgetController(맵별)로 이관, 결과 종류를 받는 InitializeResult 추가
* [261002] BP_Exit의 CreateWidget 경로에서 재생되지 않던 문제 수정: InitializeResult 제거, NativeConstruct에서 스스로 종류를 판별해 재생
* [261019] 총 소요시간(TextBlock_TotalTime, MM:SS)과 처치 수(TextBlock_KillCount) 표시 추가
* @date 2026-09-30
* @date 2026-10-01
* @date 2026-10-02
* @date 2026-10-19
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "BattleResultActivatableWidget.generated.h"

class UInv_InventoryGrid;
class UMetropiaButton;
class UMetropiaMediaImage;
class UTextBlock;

/**
 * @details
 * @details [260930] 계속하기 버튼을 누르면 ContinueLevel로 이동하고, 지정되지 않았으면 화면에 오류를 출력한다.
 * @details [261001] 전리품 그리드에 플레이어 인벤토리 아이템을 카테고리 구분 없이 표시한다. 장착 중인 장비는 제외되고 입력은 받지 않는다.
 * @details [261002] 탐험 경로 영상(PathHistoryVideo)을 위젯이 생성될 때 Image_PathHistory로 한 번 재생한다. 성공/실패 WBP가 각자 영상을 지정한다.
 * @details [261002] 영상은 위젯이 아니라 CombatSystemWidgetController가 맵별로 들고 있다. 결과창을 띄우는 쪽이 InitializeResult로 성공/실패를 넘기면
 *			그 컨트롤러에서 현재 맵의 영상을 받아 한 번 재생한다. 위젯의 PathHistoryVideo 속성은 제거했다.
 * @details [261002] 성공 결과창은 BP_Exit가 CreateWidget으로 직접 만들어 ShowBattleResult를 거치지 않는다. 그래서 만든 쪽이 값을 넘기는 방식을 버리고,
 *			위젯이 화면에 구성될 때(NativeConstruct) UCombatDeathEffectController로 자신이 성공용인지 판별해 영상을 받아 재생한다.
 * @details [261019] 결과창이 구성될 때 DungeonGameState에서 경과 시간과 처치 수를 읽어 한 번 표시한다. 시간은 MM:SS 형식이다.
 * @authors 강성근
 */
UCLASS()
class METROPIA_API UBattleResultActivatableWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 계속하기 버튼
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaButton> WBP_Button_Return;

	// 플레이어 인벤토리를 보여주는 전리품 그리드
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UInv_InventoryGrid> WBP_Grid_Loot;

	// 지정한 ItemType 태그와 하위 태그만 표시한다. 비어 있으면 모든 아이템을 표시한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Loot", meta=(Categories="GameItems"))
	FGameplayTag LootItemFilterTag;

	// 탐험 경로 영상을 재생하는 이미지
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaMediaImage> Image_PathHistory;

	// 총 소요시간 (MM:SS)
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_TotalTime;

	// 플레이어가 처치한 적 수
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_KillCount;

	// 계속하기 버튼을 눌렀을 때 이동할 레벨 (성공: CookingLevel, 실패: DungeonTest)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Level")
	TSoftObjectPtr<UWorld> ContinueLevel;

private:
	// 실제 결과 BP의 성공 여부 기록을 검증한다.
	friend class FMetropiaBattleStockResultRecordingTest;

	/**
	 * 결과창이 떠 있는 동안 어빌리티 입력을 막는 태그를 켜고 끈다. ( 261016 : KAN-992 )
	 *
	 * 결과창이 떠도 총과 수류탄이 그대로 발사됐다. 위젯 쪽에서 CommonUI의 입력 설정으로
	 * 막으려 해도, 성공 결과창은 BP_Exit가 CreateWidget으로 만들어 CommonUI 컨테이너
	 * 밖에 있기 때문에 걸리지 않는다. 그래서 상태 태그를 켜고 입력이 모이는 쪽에서 막는다.
	 *
	 * @param bOpen true면 켜고 false면 끈다.
	 */
	void SetBattleResultInputBlocked(bool bOpen);

	// 성공/실패에 맞는 탐험 경로 영상을 컨트롤러에서 받아 한 번 재생한다. 영상이 지정되지 않았거나 열기에 실패하면 화면에 오류를 출력한다.
	void PlayPathHistoryVideo();
	void RecordBattleOutcome();

	// DungeonGameState의 경과 시간(초)과 처치 수를 TextBlock_TotalTime / TextBlock_KillCount에 표시한다.
	void ShowBattleStats();

	UFUNCTION()
	void HandleContinueButtonClicked();
};
