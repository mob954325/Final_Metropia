#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/TimerHandle.h"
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

	static void ShowDamageOnActor(AActor* DamagedActor, const float Damage);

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

	static UWidgetComponent* FindOrCreateDamageWidgetComponent(AActor* DamagedActor);
	static void ConfigureDamageWidgetComponent(UWidgetComponent* DamageWidgetComponent, const AActor* DamagedActor);
	static TSubclassOf<UBattleDamageWidget> LoadDefaultDamageWidgetClass();
	static FVector GetDamageWidgetRelativeLocation(const AActor* DamagedActor);
};
