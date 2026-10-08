/**
 * @class : 캐릭터 위에 표시되는 원형 스로틀 바입니다. 스태미나를 머티리얼 파라미터로 그립니다.
 * @date 2026-07-20
 * @authors : 강성근
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaStaminaThrottleBar.generated.h"

class UOverlay;
class UImage;
class UTextBlock;
class UWidgetAnimation;
class UMaterialInstanceDynamic;
class ACharacter;
class UAbilitySystemComponent;
struct FOnAttributeChangeData;

// 스태미나 비율(0~1) 임계값과 그 이하일 때 적용할 FillColor 한 쌍
USTRUCT(BlueprintType)
struct FStaminaThrottleColorStep
{
	GENERATED_BODY()

	// 이 값 이하로 스태미나 비율이 내려가면 아래 색상을 적용 (0~1)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0", ClampMax="1.0"))
	float Threshold = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor Color = FLinearColor::White;
};

UCLASS()
class METROPIA_API UMetropiaStaminaThrottleBar : public UUserWidget
{
	GENERATED_BODY()

public:
	// 스태미나 비율 구간별 FillColor. 어느 임계값에도 해당하지 않으면 DefaultFillColor 사용
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Stamina")
	TArray<FStaminaThrottleColorStep> FillColorSteps;

	// 어떤 구간에도 해당하지 않을 때 사용할 기본 색상
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Stamina")
	FLinearColor DefaultFillColor = FLinearColor::White;

	
	// 이 스로틀 바가 바라볼 캐릭터를 지정합니다
	UFUNCTION(BlueprintCallable, Category="Metropia|Stamina")
	void SetOwnerCharacter(ACharacter* InCharacter);

	UFUNCTION(BlueprintPure, Category="Metropia|Stamina")
	ACharacter* GetOwnerCharacter() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Stamina")
	float GetStamina() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Stamina")
	float GetMaxStamina() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Stamina")
	float GetStaminaPercent() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UOverlay> MainOverlay;
	
	// 원형 스로틀 머티리얼(M_ThrottleBar)이 브러시에 지정된 이미지
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> Throttle_Image;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Stamina;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> Pop_In;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> Pop_Out;
private:
	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;

	// 이미지 브러시에서 생성한 동적 머티리얼 인스턴스 (Progress 스칼라를 조작)
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ThrottleMID;

	FDelegateHandle StaminaChangedDelegateHandle;
	FDelegateHandle MaxStaminaChangedDelegateHandle;

	// 최대치 여부 캐시(엣지 감지용)와 최초 1회 초기화 여부
	bool bIsAtMaxStamina = false;
	bool bVisibilityInitialized = false;

	UAbilitySystemComponent* GetOwnerAbilitySystemComponent() const;
	// 스태미나 비율에 맞는 FillColor 결정 (해당 구간 중 가장 낮은 임계값 우선, 없으면 기본색)
	FLinearColor ResolveFillColor(float StaminaPercent) const;
	void BindAttributeDelegates();
	void UnbindAttributeDelegates();
	void RefreshThrottleBar();
	// 최대치 여부가 바뀔 때만 가시성 전환 + Pop 애니 재생 (Tick 없이 델리게이트로 구동)
	void UpdateVisibilityState();
	void HandleStaminaChanged(const FOnAttributeChangeData& Data);
	void HandleMaxStaminaChanged(const FOnAttributeChangeData& Data);

	// Pop_Out 종료 시 실제 Collapsed 적용 (여전히 최대치일 때만)
	UFUNCTION()
	void HandlePopOutFinished();
};
