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
 * @class : 스킬 쿨타임을 표시하는 UI 슬롯 위젯
 * @detail : 쿨타임 게임플레이 이벤트에 바인딩해 프로그레스 이미지와 카운트 텍스트로 쿨타임을 재생하고 스킬 아이콘을 교체한다.
 * @author : 강성근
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
