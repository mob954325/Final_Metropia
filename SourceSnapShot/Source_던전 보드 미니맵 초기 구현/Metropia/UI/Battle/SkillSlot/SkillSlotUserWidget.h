// Created By Gorange 2026.04

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "Blueprint/UserWidget.h"
#include "SkillSlotUserWidget.generated.h"

class UTextBlock;
class UImage;
class UAbilitySystemComponent;

/**
 * 스킬 UI슬롯입니다.
 * 스킬슬롯을 표현하며, 쿨타임 이펙트를 재생시키는 역할을 합니다.
 * 스킬의 이미지도 교체합니다.
 */

UCLASS()
class METROPIA_API USkillSlotUserWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> SkillIconImage;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> ProgressImage;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> CoolDownCountText;

private:
	float CoolDownTimer = 0.0f;
	float CoolDownElipsed = 0.0f;
	bool bIsPlaying = false;
	FDelegateHandle SkillCooldownHandle;

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;

private:
	UAbilitySystemComponent* GetOwnerAbilitySystemComponent(AActor* OwnerActor) const;
	void BindCoolDownEvent();
	void SetPlaying(bool IsPlaying);

	FNumberFormattingOptions UITimerFormat;
public:
	UPROPERTY(EditAnywhere, Category="Widget")
	FGameplayTag CoolDownTag;

	UPROPERTY(EditAnywhere, Category="Widget")
	UTexture2D* SkillImage;

public:
	UFUNCTION(BlueprintCallable)
	void StartCoolDownEffect(float CoolDownTime);

	UFUNCTION(BlueprintCallable)
	void SetProgressValue(float Value);

	UFUNCTION(BlueprintCallable)
	void StartCoolDownEvent(const FGameplayTag Tag, int32 NewCount);

	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
};
