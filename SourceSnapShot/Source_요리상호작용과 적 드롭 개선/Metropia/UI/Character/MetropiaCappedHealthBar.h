/*
* [260723] 신규 생성: MetropiaCharacterHealthBar 복사본. ProgressBar 대신 Image + 머티리얼 파라미터로 체력을 그린다
* @date 2026-07-23
*/

/**
 * @class : 캐릭터 머리 위 체력 바(머티리얼 브러시 버전)입니다. Progress/색상/외곽선을 머티리얼 파라미터로 제어합니다.
 * @authors : 이창진, 강성근
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaCappedHealthBar.generated.h"

class UBattleProgressBarEffect;
class UImage;
class UMaterialInstanceDynamic;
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
	// 채움 머티리얼(Progress 스칼라)이 브러시에 지정된 이미지
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UImage> Health_Image;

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

	// 채움 색 (머티리얼 FillColor 벡터 파라미터)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Style")
	FLinearColor FillColor = FLinearColor::Red;

	// 배경 색 (머티리얼 BGColor 벡터 파라미터)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Style")
	FLinearColor BGColor = FLinearColor::Black;

	// 외곽선 색 (머티리얼 OutlineColor 벡터 파라미터)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Style")
	FLinearColor OutlineColor = FLinearColor::Black;

	// 모서리 부드러움 (머티리얼 Smooth 스칼라 파라미터). 디자이너 튜닝값
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Style")
	float Smooth = 0.01f;

	// 외곽선 두께 (머티리얼 OutlineThick 스칼라 파라미터). 디자이너 튜닝값
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Style")
	float OutlineThick = 0.03f;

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

	// 이미지 브러시에서 생성한 동적 머티리얼 인스턴스 (Progress/색상/외곽선 파라미터를 조작)
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> HealthMID;

	FDelegateHandle HealthChangedDelegateHandle;
	FDelegateHandle MaxHealthChangedDelegateHandle;

	UAbilitySystemComponent* GetOwnerAbilitySystemComponent() const;
	void BindAttributeDelegates();
	void UnbindAttributeDelegates();
	void RefreshHealthBar();
	// 색상/스무스/외곽선/종횡비 등 스타일 파라미터를 MID에 적용 (에디터 PreConstruct에서 반영)
	void ApplyMaterialStyle();
	void HandleHealthChanged(const FOnAttributeChangeData& Data);
	void HandleMaxHealthChanged(const FOnAttributeChangeData& Data);

	// 풀링된 화이트박스 4개 중 현재 Collapsed(사용 가능)인 것을 반환한다. 모두 사용 중이면 nullptr
	UBattleProgressBarEffect* FindFreeDamageEffect() const;

	// 감소한 체력 구간(NewHealth~OldHealth)에 맞춰 화이트박스의 X위치/X크기를 정하고 풀링 재생한다
	void PlayDamageSegmentEffect(float OldHealth, float NewHealth);
};
