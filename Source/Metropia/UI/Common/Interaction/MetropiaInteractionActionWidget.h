/*
* [261027] 위젯·컴포넌트 숨김 전에 애니메이션 정지와 상태 복원 처리
* @date 2026-10-27
*/
/*
* [261019] 키 이미지(CommonActionWidget)와 문장을 입력받아 표시하는 공용 상호작용 안내 위젯 추가
* [261019] 외부 호출로 WBP의 위젯 애니메이션(Anim_Flash)을 재생해 점멸시키는 PlayFlash 추가
* [261020] 점멸을 멈추고 평소 모습으로 되돌리는 StopFlash 추가, 점멸이 끝나면 평소 모습으로 복원
* @date 2026-10-20
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Engine/DataTable.h"
#include "MetropiaInteractionActionWidget.generated.h"

class UCommonActionWidget;
class UImage;
class UTextBlock;
class UTexture2D;
class UWidgetAnimation;
class UWidgetComponent;

/**
 * @brief 사용할 키와 문장을 입력받아 "[키 이미지] 문장" 형태로 보여주는 공용 안내 위젯 베이스 클래스
 * @details 키 이미지는 CommonActionWidget이 InputActionRow(IADT_Interaction 같은 CommonInputActionDataBase 행)로
 *          BP_InteractionControllerData의 브러시를 찾아 표시한다. 아이콘은 선택 사항이다.
 */
UCLASS()
class METROPIA_API UMetropiaInteractionActionWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	virtual void SetVisibility(ESlateVisibility InVisibility) override;

	// 컴포넌트를 숨기기 전에 애니메이션 정지와 디자인 복원을 완료한다.
	static void SetComponentVisibility(UWidgetComponent* Component, bool bVisible);

	// 키 행, 문장, 아이콘을 한 번에 설정한다. InIcon이 없으면 아이콘 위젯은 숨긴다.
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetInteractionAction(const FDataTableRowHandle& InInputActionRow, const FText& InActionText, UTexture2D* InIcon = nullptr);

	// 이 위젯은 직접 입력을 받지 않으므로 외부(예: 쓰레기통)가 호출해 점멸 애니메이션을 재생한다. 재생 중 다시 호출하면 처음부터 다시 재생한다.
	UFUNCTION(BlueprintCallable, Category="Interaction|Flash")
	void PlayFlash();

	// 재생 중인 점멸을 멈추고 평소 모습으로 되돌린다. 위젯을 숨기기 전에 호출한다.
	UFUNCTION(BlueprintCallable, Category="Interaction|Flash")
	void StopFlash();

	// 점멸 애니메이션 길이(초). 애니메이션이 없으면 0이다.
	UFUNCTION(BlueprintPure, Category="Interaction|Flash")
	float GetFlashDuration() const;

protected:
	virtual void NativeConstruct() override;
	virtual void SynchronizeProperties() override;

	// 점멸 애니메이션. 색과 타이밍은 BP_InteractionActionWidget의 Anim_Flash 키프레임에서 수정한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category="Interaction|Flash", meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Anim_Flash;

	// 표시할 키의 입력 액션 행. 행의 키보드 키가 곧 표시되는 키 이미지다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction",
		meta=(RowType="/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle InputActionRow;

	// 키 옆에 표시할 문장
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
	FText ActionText;

	// 문장 앞에 표시할 선택 아이콘
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
	TObjectPtr<UTexture2D> Icon;

	// 키 이미지 표현용 ActionWidget
	UPROPERTY(BlueprintReadOnly, Category="Interaction", meta=(BindWidget))
	TObjectPtr<UCommonActionWidget> CommonActionWidget_Key;

	// 문장 표현용 TextBlock
	UPROPERTY(BlueprintReadOnly, Category="Interaction", meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlock_ActionText;

	// 선택 아이콘. 위젯이 없거나 Icon이 비어 있으면 표시하지 않는다.
	UPROPERTY(BlueprintReadOnly, Category="Interaction", meta=(BindWidgetOptional))
	TObjectPtr<UImage> Image_Icon;

private:
	void RefreshAction();
};
