#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "WeaponHUDFeedbackState.h"
#include "MetropiaWeaponHUDFeedbackSettings.h"
#include "MetropiaWeaponHUDFeedbackWidget.generated.h"

class UImage;
class UTextBlock;

// Paints only the existing weapon slot's contour. All state is cosmetic.
UCLASS()
class METROPIA_API UMetropiaWeaponHUDFeedbackWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UMetropiaWeaponHUDFeedbackWidget(const FObjectInitializer& Initializer);
    void SetTargets(UImage* Icon, UTextBlock* Ammo);
    void Configure(const FMetropiaWeaponHUDFeedbackSettings& InSettings);
    void ObserveWeapon(const void* Weapon, bool BaseWeapon, int32 TotalAmmo, bool InfiniteReserve);
    void NotifyShot(const void* Weapon);
    void RestoreTargets();

protected:
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    virtual void NativeDestruct() override;
    virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
        const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
        int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
    void ApplyFrame();
    UPROPERTY(Transient) TObjectPtr<UImage> WeaponIcon;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> AmmoText;
    UPROPERTY() FSlateBrush OutlineBrush;
    UPROPERTY() FSlateBrush GlowBrush;
    UPROPERTY(Transient) FMetropiaWeaponHUDFeedbackSettings Settings;
    FWidgetTransform IconTransform;
    FWidgetTransform AmmoTransform;
    FSlateColor AmmoColor;
    FWeaponHUDFeedbackState Feedback;
};
