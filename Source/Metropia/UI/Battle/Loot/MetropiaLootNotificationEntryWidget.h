#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaLootNotificationEntryWidget.generated.h"

class UImage;
class USizeBox;
class UTextBlock;
class UTexture2D;
class UWidgetAnimation;
class UMetropiaLootNotificationEntryWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMetropiaLootNotificationExpired, UMetropiaLootNotificationEntryWidget*, Entry);

/**
 * @brief 아이콘, 아이템이름, 개수를 가진 위젯
 * @author 이성호
 * @details 아이콘, 이름, 개수를 보여주는 위젯으로 사라질 때 FadeOut애니메이션을 실행한다.
 */
UCLASS(Blueprintable)
class METROPIA_API UMetropiaLootNotificationEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FMetropiaLootNotificationExpired OnExpired;

	void SetItem(const FText& Name, int32 Count, UTexture2D* Icon);
	void StartLifetime();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> ItemIcon;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<USizeBox> IconBox;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemCountText;

	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> FadeOutAnimation;
	
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AddAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Loot|Timing", meta=(ClampMin="0.01"))
	float DisplayDuration = 2.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Loot|Timing", meta=(ClampMin="0.01"))
	float FadeDuration = 0.3f;

private:
	void StartFade();
	void FinishLifetime();

	UFUNCTION()
	void HandleFadeAnimationFinished();

	FTimerHandle FadeDelayTimer;
	float FadeElapsed = 0.f;
	bool bFading = false;

};
