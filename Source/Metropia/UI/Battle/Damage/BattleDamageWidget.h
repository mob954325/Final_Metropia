#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/TimerHandle.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateColor.h"
#include "MetropiaDamageNumberSplit.h"
#include "BattleDamageWidget.generated.h"

class UTextBlock;
class UWidgetAnimation;
class UWidgetComponent;
class AActor;

/**
 *	@brief	적, 플레이어 캐릭터가 맞으면 띄울 데미지 위젯
 *	@author	이창진
 *	
 *	@note	TAG : 데미지 위젯
 *	@note	[261021] 헤드샷(치명타 존 적중)이면 빨간색·1.5배 글씨. 샷건/미니건은 숫자를 여러 개로 나눠 동시에 띄운다(UI 연출만). ( KAN-1025 )
 *			액터마다 위젯 컴포넌트를 MaxDamageWidgetsPerActor개까지 만들어 돌려 쓴다.
 */
UCLASS()
class METROPIA_API UBattleDamageWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components", meta = (BindWidget))
	TObjectPtr<UTextBlock> TextBlock_Damage;
		
	UPROPERTY(meta = (BindWidgetAnim), Transient = true)
	TObjectPtr<UWidgetAnimation> Animation_DamageAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|Battle|Damage|Position")
	FVector2D DamageWidgetXYOffset = FVector2D::ZeroVector;
	
	UFUNCTION(BlueprintCallable, Category="Metropia|Battle|Damage")
	void UpdateDamage(const float Damage);

	// 헤드샷 글씨(색·크기)를 적용해 숫자를 띄운다. bCritical이 false면 원래 글씨로 되돌린다.
	void UpdateDamageStyled(const float Damage, const bool bCritical);

	// 헤드샷 데미지 글씨 색
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|Battle|Damage|Critical")
	FSlateColor CriticalColor = FSlateColor(FLinearColor(1.f, 0.06f, 0.04f, 1.f));

	// 헤드샷 데미지 글씨 크기 배율(기존 대비)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|Battle|Damage|Critical")
	float CriticalFontScale = 1.5f;

	// 나눈 숫자 사이 간격(화면 px, 1080p 기준). 헤드샷이면 글씨 배율만큼 넓힌다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|Battle|Damage|Split")
	float SplitSpacingPixels = 62.f;

	// 짧은 시간에 연달아 맞은 묶음(샷건 펠릿 여러 발)은 이 높이(화면 px)씩 위로 쌓는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|Battle|Damage|Split")
	float SplitRowPixels = 38.f;

	// 이 시간(초) 안에 다시 맞으면 다음 줄에 쌓는다. 지나면 첫 줄부터.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|Battle|Damage|Split")
	float SplitRowWindow = 0.25f;

	// 나눈 숫자 위치의 무작위 흔들림(화면 px). 완전히 겹치지 않게 한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|Battle|Damage|Split")
	FVector2D SplitJitterPixels = FVector2D(8.f, 6.f);

	static void ShowDamageOnActor(AActor* DamagedActor, const float Damage);

	// [261021] 헤드샷 여부와 숫자 분산 설정을 받아 띄운다. 나눈 숫자의 합은 Damage(반올림)와 같다.
	static void ShowDamageOnActor(AActor* DamagedActor, const float Damage, const bool bCritical, const FMetropiaDamageNumberSplit& Split);

	static constexpr int32 MaxDamageWidgetsPerActor = 16;

protected:
	static float ComputeSafetyHideDelaySeconds(float AnimationStartTime, float AnimationEndTime, float BufferSeconds);

private:
	UFUNCTION()
	void HandleDamageAnimationFinished();

	void HideDamageWidget();

	FTimerHandle SafetyHideTimerHandle;

	static constexpr float SafetyHideBufferSeconds = 0.3f;

	TWeakObjectPtr<UWidgetComponent> OwningDamageWidgetComponent;

	static const FName DamageWidgetComponentName;

	static UWidgetComponent* FindOrCreateDamageWidgetComponent(AActor* DamagedActor, int32 SlotIndex = 0);
	static UWidgetComponent* ShowOneDamageNumber(AActor* DamagedActor, int32 SlotIndex, float Value, bool bCritical, const FVector& WorldOffset);
	static FName MakeDamageWidgetComponentName(int32 SlotIndex);

	// 헤드샷 글씨에서 원래 글씨로 돌아올 때 쓰는 원래 값
	bool bDefaultStyleCached = false;
	FSlateFontInfo DefaultFont;
	FSlateColor DefaultColor;
	static void ConfigureDamageWidgetComponent(UWidgetComponent* DamageWidgetComponent, const AActor* DamagedActor);
	static TSubclassOf<UBattleDamageWidget> LoadDefaultDamageWidgetClass();
	static FVector GetDamageWidgetRelativeLocation(const AActor* DamagedActor);
};
