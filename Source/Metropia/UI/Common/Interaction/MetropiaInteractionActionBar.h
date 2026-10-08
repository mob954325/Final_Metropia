/*
* [261002] WBP_InteractionActionBar에서 Is Variable이 체크된 위젯만 바인딩
* [261002] 상호작용 대상 이름과 행동 목록 설정 메소드 추가
* @date 2026-10-02
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "MetropiaInteractionActionBar.generated.h"

class UCommonListView;
class UMetropiaInteractionEntryData;
class UTextBlock;

/**
 * @brief 상호작용 대상 이름과 행동 목록을 노출하는 위젯 베이스 클래스
 */
UCLASS()
class METROPIA_API UMetropiaInteractionActionBar : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetTargetName(const FText& InTargetName);

	// 전달된 순서대로 행동 목록을 교체한다. 빈 배열을 전달하면 목록을 비운다.
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetInteractionActions(const TArray<FText>& InActionTexts);

	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetInteractionData(const FText& InTargetName, const TArray<FText>& InActionTexts);

	UFUNCTION(BlueprintCallable, Category="Interaction")
	void ClearInteractionData();

protected:
	virtual void NativeConstruct() override;

	// 상호작용 대상 이름
	UPROPERTY(BlueprintReadOnly, Category="Interaction", meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_ItemName;

	// 상호작용 행동 목록
	UPROPERTY(BlueprintReadOnly, Category="Interaction", meta=(BindWidget))
	TObjectPtr<UCommonListView> CommonListView_Elements;

private:
	void RefreshTargetName();
	void RefreshInteractionActions();

	// 위젯 생성 전 설정하거나 화면에 다시 추가해도 마지막 데이터를 유지한다.
	UPROPERTY(Transient)
	FText CachedTargetName;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMetropiaInteractionEntryData>> CachedInteractionEntries;
};
