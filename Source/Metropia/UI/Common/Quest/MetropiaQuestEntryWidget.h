/*
* [261109] FadeOut 종료 통지 대상을 퀘스트 서브시스템에서 엔트리 데이터의 OnFadeOutFinished로 변경
* @date 2026-11-09
* [261006] 퀘스트 목록 엔트리 위젯 베이스 클래스 추가 (IUserObjectListEntry 구현)
* [261006] 리스트 아이템 데이터를 받아 제목/목표/카운트 텍스트 표시
* [261006] 퀘스트 완료 시 색상 비활성화, Image_Check 표시, Image_Icon 숨김 처리
* [261013] Text_Description 바인딩 추가 및 설명/목표 문구 분리 표시
* [261016] 퀘스트 추가·제거 시 Anim_FadeIn/Anim_FadeOut 재생, FadeOut 종료를 퀘스트 서브시스템에 통지
* [261016] ActiveColor/InactiveColor 제거, FadeIn을 제목 → 설명·목표 순서로 구성, 황금 하이라이트 Start/End 애니메이션 추가
* [261019] 완료 텍스트에 줄별 취소선 진행 연출 추가, 재사용 시 취소선·클리핑 초기화
* [261019] 하이라이트 마스크·진행량 코드 삭제, RetainerBox_Highlight Scale 애니메이션 방식으로 변경
*/
// @date 2026-10-06
// @date 2026-10-13
// @date 2026-10-16
// @date 2026-10-19
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaQuestEntryWidget.generated.h"

class UImage;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UMetropiaQuestEntryData;
class UTextBlock;
class UWidget;
class UWidgetAnimation;

/**
 * @brief 퀘스트 목록(ListView)에 들어가는 엔트리 위젯의 베이스 클래스
 * @details ListView의 EntryWidgetClass로 쓰려면 IUserObjectListEntry 구현이 필요하다.
 *			WBP_QuestEntryWidget의 부모 클래스로 지정한다.
 *			아이템(UMetropiaQuestEntryData)의 제목, 목표 내용, "( 현재 / 목표 )" 카운트를 텍스트로 표시한다.
 *			퀘스트 설명은 Text_Description에, 목표 표시 문구는 Text_Objective에 각각 표시한다.
 *			퀘스트가 완료(현재 카운트 >= 목표 카운트)되면 Image_Check를 Visible, Image_Icon을 Hidden으로 바꾼다.
 *			미완료면 Image_Check Hidden, Image_Icon Visible이다. 텍스트 색상은 바꾸지 않는다.
 *
 *			[261016] 연출은 WBP_QuestEntryWidget에 같은 이름으로 만든 애니메이션을 재생한다. 애니메이션이 없으면 연출 없이 처리한다.
 *			- Anim_FadeIn: 엔트리가 목록에 추가될 때. Horizontal_Title이 먼저 나타나고, 끝나면 Horizontal_Description과 Horizontal_Objective가 함께 나타난다.
 *			- Anim_FadeOut: 완료 표시를 유지한 뒤 목록에서 빠지기 직전. Vertical_Root 전체가 사라지고, 끝나면 엔트리 데이터의 OnFadeOutFinished로 목록 위젯에 알려 다음 퀘스트를 표시한다.
 *			- Anim_HighlightStart: RetainerBox_Highlight의 투명도를 1로 올리고 Scale X를 0 -> 1로 키워 황금 그라데이션 배경이 좌에서 우로 뻗어 유지된다.
 *			  FadeIn 시작과 퀘스트 완료 즉시 재생한다.
 *			- Anim_HighlightEnd: RetainerBox_Highlight의 투명도만 1 -> 0으로 줄여 배경을 지운다. 퀘스트가 추가되어 시작한 하이라이트는
 *			  Anim_HighlightStart 길이 + HighlightEndExtraDelay 뒤에, 완료로 유지 중인 하이라이트는 FadeOut과 함께 재생한다.
 */
UCLASS()
class METROPIA_API UMetropiaQuestEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	UMetropiaQuestEntryWidget(const FObjectInitializer& ObjectInitializer);

	// Anim_FadeOut과 Anim_HighlightEnd를 함께 재생하고, FadeOut이 끝나면 엔트리 데이터의 OnFadeOutFinished로 알린다. 애니메이션이 없으면 바로 알린다.
	void PlayFadeOut();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// IUserObjectListEntry 인터페이스
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	virtual void NativeOnEntryReleased() override;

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

	// 내용 뒤에 깔리는 황금 그라데이션 배경(Image_Highlight)을 감싼 RetainerBox. 테두리를 투명하게 블랜드하는 머티리얼 인스턴스가 적용된다.
	// Anim_HighlightEnd가 이 위젯의 투명도를 1 -> 0으로 움직여 배경을 지우며, 평소에는 투명하다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UWidget> RetainerBox_Highlight;

	// 퀘스트가 추가되어 하이라이트가 시작된 뒤 Anim_HighlightEnd를 재생하기까지 Anim_HighlightStart 길이에 더하는 시간(초)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry", meta=(ClampMin="0.0", Units="s"))
	float HighlightEndExtraDelay = 1.0f;

	// 퀘스트 엔트리가 목록에 추가되어 FadeIn이 시작될 때 재생하는 UI 사운드 ID. 비우면 재생하지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry|Sound")
	FName QuestStartSoundId = TEXT("UI_QuestStart");

	// 퀘스트가 완료 처리되는 순간 재생하는 UI 사운드 ID. 비우면 재생하지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry|Sound")
	FName QuestEndSoundId = TEXT("UI_QuestEnd");

	// 각 줄의 텍스트 배치와 폰트 메트릭을 따르는 기본 TextBlock 취소선용 UI 머티리얼.
	// StrikeProgress(0~1)로 줄 안에서만 왼쪽부터 드러나며 기존 텍스트와 함께 FadeOut된다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry|StrikeThrough")
	TObjectPtr<UMaterialInterface> StrikeThroughMaterial;

	// 완료 순간 취소선을 그리는 시간. 완료 상태로 다시 표시되는 항목은 완성된 선을 보여준다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="MetropiaWidget|Quest|Entry|StrikeThrough", meta=(ClampMin="0.0", Units="s"))
	float StrikeThroughTime = 1.0f;

	// Anim_FadeOut이 투명도를 움직이는 전체 내용 루트
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UWidget> Vertical_Root;

	// Anim_FadeIn이 순서대로 투명도를 움직이는 세 줄. 제목 줄이 먼저, 설명·목표 줄이 그다음에 함께 나타난다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UWidget> Horizontal_Title;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UWidget> Horizontal_Description;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UWidget> Horizontal_Objective;

	// 퀘스트가 목록에 추가될 때 재생한다. 제목 줄 투명도 0 -> 1, 끝나면 설명·목표 줄 투명도 0 -> 1
	UPROPERTY(Transient, BlueprintReadOnly, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_FadeIn;

	// 퀘스트가 제거되기 직전에 재생한다. Vertical_Root 투명도 1 -> 0
	UPROPERTY(Transient, BlueprintReadOnly, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_FadeOut;

	// 하이라이트 시작. 배경(RetainerBox_Highlight)이 보이게 되고, Scale X가 0 -> 1로 커지며 좌에서 우로 뻗어 그대로 유지된다.
	UPROPERTY(Transient, BlueprintReadOnly, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_HighlightStart;

	// 하이라이트 종료. RetainerBox_Highlight의 투명도만 1 -> 0
	UPROPERTY(Transient, BlueprintReadOnly, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_HighlightEnd;

private:
	friend class FMetropiaQuestStrikeThroughTest;

	void SetStrikeThroughProgress(float Progress);
	void RefreshStrikeThrough(bool bCompleted);
	void ClearStrikeThrough();
	TMap<TWeakObjectPtr<UTextBlock>, EWidgetClipping> StrikeThroughOriginalClipping;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> StrikeThroughDynamicMaterial;

	float StrikeThroughElapsed = 0.f;
	bool bStrikeThroughPlaying = false;
	bool bStrikeThroughApplied = false;

	// 완료 여부에 따라 Icon/Check 표시를 일괄 적용한다. 풀링된 엔트리가 재사용되므로 매번 양쪽 상태를 모두 설정한다.
	void ApplyCompletionState(bool bCompleted);

	// 바인딩된 데이터의 내용을 표시하고 연출 상태를 맞춘다. 데이터가 바뀔 때마다 다시 호출된다.
	void RefreshFromData();

	// FadeIn이 예약됐고 위젯이 목록에 추가(구성)된 상태면 FadeIn과 하이라이트 시작을 재생한다.
	// 아이템 설정과 구성의 순서가 바뀌어도 한 번만 재생된다.
	void TryPlayFadeIn();

	// 새 퀘스트는 FadeIn 예약, FadeOut 중이면 투명 유지, 그 외에는 불투명으로 맞춘다. 연출 중인 애니메이션은 끊지 않는다.
	void ApplyFadeState(UMetropiaQuestEntryData* EntryData);

	// 하이라이트를 보여준다. bHold가 참이면 예약된 End 없이 FadeOut까지 유지한다. (퀘스트 완료)
	void PlayHighlightStart(bool bHold);

	// 하이라이트가 보이는 상태일 때만 사라지게 한다. 보이지 않을 때 재생하면 한 번 번쩍이므로 건너뛴다.
	void PlayHighlightEnd();

	// 진행 중인 연출을 모두 멈추고 평소 표시(내용 불투명, 하이라이트 숨김)로 되돌린다.
	void ResetPresentation();

	void SetRootOpacity(float Opacity);
	void SetContentOpacity(float Opacity);
	void UnbindData();

	UFUNCTION()
	void HandleFadeOutFinished();

	// 지금 바인딩된 퀘스트. 다른 퀘스트로 재사용되면 진행 중인 연출을 멈춘다.
	FName BoundQuestId;

	// Anim_FadeOut 재생 중이며 종료를 알려야 하는 상태. 멈춘 애니메이션의 종료 콜백을 무시하는 데 쓴다.
	bool bFadeOutPlaying = false;

	// 위젯이 목록에 추가되어 구성된 상태. 구성되기 전에는 애니메이션을 재생하지 않고 예약만 한다.
	bool bConstructed = false;

	// 이 엔트리에서 재생해야 하는 FadeIn이 남아 있다.
	bool bPendingFadeIn = false;

	// 하이라이트가 보이는 상태와, 퀘스트 완료로 FadeOut까지 유지해야 하는 상태
	bool bHighlightVisible = false;
	bool bHighlightHeld = false;

	// 퀘스트 추가로 시작한 하이라이트가 End를 재생하기까지 남은 시간. 0보다 작으면 대기 중이 아니다.
	float HighlightEndDelay = -1.f;

	// 직전 갱신의 완료 여부. 미완료 → 완료로 바뀐 순간에만 완료 하이라이트를 재생한다.
	bool bPrevCompleted = false;

	// 지금 표시 중인 데이터와 그 변경 알림 구독
	TWeakObjectPtr<UMetropiaQuestEntryData> BoundData;
	FDelegateHandle DataChangedHandle;
};
