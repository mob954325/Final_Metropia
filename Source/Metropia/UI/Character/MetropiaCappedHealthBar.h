/*
* [260927] 색상 데이터 에셋 참조 및 공용 게이지바 위젯 사용으로 변경
* [260927] 체력 비율에 따른 FillColor 단계 변경 기능 추가
*/

/**
 * @class : 캐릭터 머리 위 체력 바(머티리얼 브러시 버전)입니다. Progress/색상/외곽선을 머티리얼 파라미터로 제어합니다.
 * @authors : 강성근
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaCappedHealthBar.generated.h"

class UBattleProgressBarEffect;
class UMetropiaGuageBar;
class UMetropiaHealthBarColorDataAsset;
class UTextBlock;
class ACharacter;
class UAbilitySystemComponent;
class UWidgetAnimation;
struct FOnAttributeChangeData;
struct FGameplayCueParameters;

UCLASS()
class METROPIA_API UMetropiaCappedHealthBar : public UUserWidget
{
	GENERATED_BODY()

public:
	// 채움 머티리얼(Progress 스칼라)이 브러시에 지정된 이미지: 공용 게이지바 위젯 내부에서 관리
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaGuageBar> GuageBar_Health;

	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Health;

	// 이 체력바가 바라볼 캐릭터를 지정합니다
	UFUNCTION(BlueprintCallable, Category="Metropia|Health")
	void SetOwnerCharacter(ACharacter* InCharacter);

	UFUNCTION(BlueprintPure, Category="Metropia|Health")
	ACharacter* GetOwnerCharacter() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Health")
	float GetHealth() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Health")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintCallable, Category="Metropia|Font")
	void SetFontSize(float FontSize);

	UFUNCTION(BlueprintCallable, Category="Metropia|Font")
	void SetFontTextContent(FText TextContent);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Font")
	float TextFontSize = 20.0f;

	// 어느 색상 단계에도 해당하지 않을 때 사용할 채움 색 (머티리얼 FillColor 벡터 파라미터): 데이터 에셋에서 설정
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Style")
	TObjectPtr<UMetropiaHealthBarColorDataAsset> HealthColorDataAsset;

	// GameplayCue 피격 이벤트 분기. 캐릭터의 IGameplayCueInterface 핸들러가 호출해 피격 애니메이션을 재생한다
	void OnHitCue(const FGameplayCueParameters& Parameters);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> Bounce_BG;

	UPROPERTY(meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> BounceColor_BG;

	UPROPERTY(meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> Tilt_Left;

	UPROPERTY(meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> Tilt_Right;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UBattleProgressBarEffect> WhiteBox_0;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UBattleProgressBarEffect> WhiteBox_1;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UBattleProgressBarEffect> WhiteBox_2;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UBattleProgressBarEffect> WhiteBox_3;

private:
	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;

	FDelegateHandle HealthChangedDelegateHandle;
	FDelegateHandle MaxHealthChangedDelegateHandle;

	UAbilitySystemComponent* GetOwnerAbilitySystemComponent() const;
	void BindAttributeDelegates();
	void UnbindAttributeDelegates();
	void RefreshHealthBar();
	FLinearColor ResolveFillColor(float HealthPercent) const;
	void HandleHealthChanged(const FOnAttributeChangeData& Data);
	void HandleMaxHealthChanged(const FOnAttributeChangeData& Data);

	// 풀링된 화이트박스 4개 중 현재 Collapsed(사용 가능)인 것을 반환한다. 모두 사용 중이면 nullptr
	UBattleProgressBarEffect* FindFreeDamageEffect() const;

	// 감소한 체력 구간(NewHealth~OldHealth)에 맞춰 화이트박스의 X위치/X크기를 정하고 풀링 재생한다
	void PlayDamageSegmentEffect(float OldHealth, float NewHealth);
};
