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
 *	@note	헤드샷 스타일을 유지하며, 분산 숫자는 0.1초 간격으로 독립 재생한다(UI 연출만).
 *			재생이 끝난 위젯만 재사용하므로 연속 피격이 이전 숫자를 덮어쓰지 않는다.
 */
UCLASS()
class METROPIA_API UBattleDamageWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components", meta = (BindWidget))
	TObjectPtr<UTextBlock> TextBlock_Damage;
		
	UPROPERTY(meta = (BindWidgetAnim), Transient)
	TObjectPtr<UWidgetAnimation> Animation_DamageAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|Battle|Damage|Position")
	FVector2D DamageWidgetXYOffset = FVector2D::ZeroVector;
	
	UFUNCTION(BlueprintCallable, Category="Metropia|Battle|Damage")
	void UpdateDamage(const float Damage);

	// 헤드샷 글씨(색·크기)를 적용해 숫자를 띄운다. bCritical이 false면 원래 글씨로 되돌린다.
	void UpdateDamageStyled(const float Damage, const bool bCritical);

	// Bounds of the entire pop/rise animation, relative to the component's anchor.
	FBox2D GetDamageAnimationBounds(const FVector2D& LayoutSize, const FVector2D& ComponentPivot) const;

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

protected:
	virtual void NativeDestruct() override;

private:
	void UpdateDamageTextAndStyle(float Damage, bool bCritical);
	void UpdateDamageAnimation();
	void ApplyDamageAnimation(double ElapsedSeconds);
	void HideDamageWidget();

	FTimerHandle DamageAnimationTimerHandle;
	double DamageAnimationStartTime = 0.0;
	bool bDamageAnimationActive = false;
	bool bPresentationDefaultsCached = false;
	FWidgetTransform DefaultRenderTransform;
	float DefaultRenderOpacity = 1.f;
	FGuid ActiveShotPresentationId;

	TWeakObjectPtr<UWidgetComponent> OwningDamageWidgetComponent;

	static const FName DamageWidgetComponentName;

	static UWidgetComponent* FindOrCreateDamageWidgetComponent(AActor* DamagedActor);
	static UWidgetComponent* ShowOneDamageNumber(AActor* DamagedActor, float Value, bool bCritical, const FVector& WorldOffset);

	// 헤드샷 글씨에서 원래 글씨로 돌아올 때 쓰는 원래 값
	bool bDefaultStyleCached = false;
	FSlateFontInfo DefaultFont;
	FSlateColor DefaultColor;
	static void ConfigureDamageWidgetComponent(UWidgetComponent* DamageWidgetComponent, const AActor* DamagedActor);
	static TSubclassOf<UBattleDamageWidget> LoadDefaultDamageWidgetClass();
	static FVector GetDamageWidgetRelativeLocation(const AActor* DamagedActor);
};
