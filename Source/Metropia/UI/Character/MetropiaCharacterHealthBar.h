/*
* [260927] 캐릭터 체력바의 바인딩 타입을 공용 게이지바로 변경
* @date 2026-09-27
*/

/*
* [260713] GameplayCue 피격 분기 OnHitCue와 HitAnim 추가 - 위젯 피격 애니메이션 재생
* [260714] 데미지 화이트박스 풀링 재생(감소 구간 배치) 추가
* @date 2026-07-14
*/

/**
 * @class : 캐릭터 머리 위에 있는 체력 바입니다.
 * @authors : 이창진, 강성근
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaCharacterHealthBar.generated.h"

class UBattleProgressBarEffect;
class UMetropiaGuageBar;
class UTextBlock;
class ACharacter;
class UAbilitySystemComponent;
class UWidgetAnimation;
struct FOnAttributeChangeData;
struct FGameplayCueParameters;

UCLASS()
class METROPIA_API UMetropiaCharacterHealthBar : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UMetropiaGuageBar> Health_ProgressBar;
	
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

	// 이 값을 바꾸면 진행바 채우기 색이 바뀝니다 (예: 체력=빨강, 스태미나=노랑)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Style")
	FLinearColor FillColor = FLinearColor::Red;

	// GameplayCue 피격 이벤트 분기. 캐릭터의 IGameplayCueInterface 핸들러가 호출해 피격 애니메이션을 재생한다
	void OnHitCue(const FGameplayCueParameters& Parameters);

	// 풀에서 되살아난 캐릭터를 위해 연출을 멈추고, 풀린 델리게이트를 다시 걸고, 체력을 보간 없이 맞춘다. ( 261022 )
	void ResetForReuse();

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

	// 위젯이 뷰포트에서 빠졌다 다시 붙으면(NativeDestruct) 델리게이트가 풀린다. 주인이 있는데 풀려 있으면 다시 건다. ( 261022 )
	void EnsureAttributeDelegatesBound();
	void RefreshHealthBar(bool bImmediate = false);
	void ApplyFillStyle();
	void HandleHealthChanged(const FOnAttributeChangeData& Data);
	void HandleMaxHealthChanged(const FOnAttributeChangeData& Data);

	// 풀링된 화이트박스 4개 중 현재 Collapsed(사용 가능)인 것을 반환한다. 모두 사용 중이면 nullptr
	UBattleProgressBarEffect* FindFreeDamageEffect() const;

	// 감소한 체력 구간(NewHealth~OldHealth)에 맞춰 화이트박스의 X위치/X크기를 정하고 풀링 재생한다
	void PlayDamageSegmentEffect(float OldHealth, float NewHealth);
};
