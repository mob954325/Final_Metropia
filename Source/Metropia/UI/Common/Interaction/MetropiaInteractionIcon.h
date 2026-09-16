#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaInteractionIcon.generated.h"

class UImage;
/**
 * @authors 강성근
 * @details 상호작용 가능할때 액터위에 생성되는 위젯
 *
 *			[260727] Fade_In 재생 기준을 Visibility 변경 시점으로 옮겼다. Tick을 쓰지 않는다.
 *			- 표시(Visible/HitTestInvisible/SelfHitTestInvisible)로 바뀔 때마다 Fade_In을 정방향으로 재생한다.
 *			  숨김 후 재표시에서도 항상 재생된다.
 *			- 숨김(Hidden/Collapsed)으로 바뀔 때는 Fade_In을 역재생한 뒤에 실제로 숨긴다.
 *
 *			주의 1: SetVisibility(Collapsed)는 즉시 반영되지 않는다. 역재생이 끝난 뒤에 적용되므로
 *			호출 직후 GetVisibility()를 읽으면 아직 표시 상태다. 이 위젯 한정 규약이다.
 *
 *			주의 2: 이 위젯을 담은 UWidgetComponent는 항상 visible로 두어야 한다. 컴포넌트를 숨기면
 *			Slate가 위젯을 tick하지 않아 애니메이션이 진행되지 않는다. 표시/숨김은 이 위젯의 Visibility로만 한다.
 */
UCLASS()
class METROPIA_API UMetropiaInteractionIcon : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * @brief 표시/숨김 전환을 가로채 Fade_In을 재생한다.
	 * @details 표시 전환은 Super를 먼저 호출한 뒤 재생한다. Collapsed 상태에서는 Slate가 위젯을 tick하지 않아
	 *			애니메이션이 진행되지 않으므로 순서를 바꾸면 안 된다.
	 *			숨김 전환은 Super를 미루고 역재생부터 시작한다. 같은 이유로 먼저 숨기면 역재생이 진행되지 않는다.
	 */
	virtual void SetVisibility(ESlateVisibility InVisibility) override;

	// 이 대상을 한 번이라도 루팅했는지에 따라 원형 아이콘과 체크 아이콘을 전환한다.
	void SetLooted(bool bInLooted);

	/**
	 * @brief 실제 상호작용 가능 거리에 들어왔는지에 따라 Activate 애니메이션을 정/역재생한다.
	 * @details 요청은 즉시 반영되지 않을 수 있다. Fade_In 재생 중이면 미뤄두고 Fade_In이 끝난 뒤에 적용한다.
	 *
	 *			[260727] 미루는 이유: WBP에서 Fade_In과 Activate가 둘 다 RenderTransform을
	 *			(MovieScene2DTransformTrack) 애니메이트한다. 동시에 재생하면 시퀀서 평가 순서에 따라
	 *			한쪽이 다른 쪽 값을 덮어써서 아이콘이 스케일 0 등에 묶여 화면에서 사라진다.
	 *
	 *			숨김 상태에서도 미룬다. Collapsed면 Slate가 위젯을 tick하지 않아 재생이 진행되지 않는데
	 *			"재생했다"고 기록만 남으면 다음 표시 때 상태가 어긋난다.
	 */
	void SetActivated(bool bInActivated);

protected:
	virtual void NativeOnInitialized() override;

	/**
	 * @brief Fade_In 재생이 끝났을 때 호출된다. 정방향과 역방향 종료가 모두 여기로 들어온다.
	 * @details 역방향이면 미뤄둔 실제 숨김을 적용한다. 정방향이면 미뤄둔 Activate를 적용한다.
	 */
	UFUNCTION()
	void HandleFadeAnimationFinished();

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> Image_Circle;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> Image_Check;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> Activate;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> Fade_In;

private:
	// 요청받은 Visibility가 숨김에 해당하는지 판단한다. 월드 없이 검증하기 위해 순수 static으로 둔다.
	static bool IsHiddenVisibility(ESlateVisibility InVisibility);

	// 지금 Activate를 적용해도 되는 상태면 적용한다. 아니면 아무것도 하지 않고 다음 기회를 기다린다.
	void TryApplyActivated();

	// 역재생이 끝나면 적용할 숨김 값. 역재생 중이 아니면 사용하지 않는다.
	ESlateVisibility PendingHideVisibility = ESlateVisibility::Collapsed;

	// 역재생 진행 중 표시가 되면 뒤늦게 도착하는 종료 콜백을 무시하기 위한 가드.
	bool bIsFadingOut = false;

	// Activate 애니메이션을 같은 방향으로 중복 재생하지 않기 위한 현재 상태.
	bool bIsActivated = false;
	
	// 호출 측이 요청한 활성 상태. bIsActivated와 다르면 아직 반영되지 않은 요청이 남아 있다는 뜻이다.
	bool bDesiredActivated = false;
};
