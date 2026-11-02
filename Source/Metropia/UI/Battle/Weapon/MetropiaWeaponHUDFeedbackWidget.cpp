#include "MetropiaWeaponHUDFeedbackWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"
#include "UObject/ConstructorHelpers.h"

UMetropiaWeaponHUDFeedbackWidget::UMetropiaWeaponHUDFeedbackWidget(const FObjectInitializer& Initializer)
    : Super(Initializer)
{
    static ConstructorHelpers::FObjectFinder<UTexture2D> Outline(TEXT("/Game/Assets/UI/Battle/HUD/WeaponFeedback/T_WeaponHUDOutline"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> Glow(TEXT("/Game/Assets/UI/Battle/HUD/WeaponFeedback/T_WeaponHUDGlow"));
    OutlineBrush.SetResourceObject(Outline.Object);
    GlowBrush.SetResourceObject(Glow.Object);
    OutlineBrush.DrawAs = GlowBrush.DrawAs = ESlateBrushDrawType::Image;
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UMetropiaWeaponHUDFeedbackWidget::SetTargets(UImage* Icon, UTextBlock* Ammo)
{
    RestoreTargets();
    Feedback.Reset();
    WeaponIcon = Icon;
    AmmoText = Ammo;
    if (IsValid(Icon)) IconTransform = Icon->GetRenderTransform();
    if (IsValid(Ammo))
    {
        AmmoTransform = Ammo->GetRenderTransform();
        AmmoColor = Ammo->GetColorAndOpacity();
    }
}

void UMetropiaWeaponHUDFeedbackWidget::ObserveWeapon(const void* Weapon, bool BaseWeapon, int32 TotalAmmo, bool InfiniteReserve)
{
    Feedback.Observe(Weapon, BaseWeapon, TotalAmmo, InfiniteReserve);
    ApplyFrame();
    if (auto Widget = GetCachedWidget()) Widget->Invalidate(EInvalidateWidgetReason::Paint);
}

void UMetropiaWeaponHUDFeedbackWidget::NotifyShot(const void* Weapon)
{
    Feedback.Shot(Weapon);
}

void UMetropiaWeaponHUDFeedbackWidget::Configure(const FMetropiaWeaponHUDFeedbackSettings& InSettings)
{
    Settings = InSettings;
    Settings.OutlineOpacity = FMath::IsFinite(Settings.OutlineOpacity) ? FMath::Clamp(Settings.OutlineOpacity, 0.f, 1.f) : 1.f;
    Settings.GlowOpacity = FMath::IsFinite(Settings.GlowOpacity) ? FMath::Clamp(Settings.GlowOpacity, 0.f, 1.f) : 0.f;
    Feedback.Configure(Settings.MakeTimingConfig());
    ApplyFrame();
    if (auto Widget = GetCachedWidget()) Widget->Invalidate(EInvalidateWidgetReason::Paint);
}

void UMetropiaWeaponHUDFeedbackWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    Feedback.Tick(InDeltaTime);
    ApplyFrame();
    if (auto Widget = GetCachedWidget()) Widget->Invalidate(EInvalidateWidgetReason::Paint);
}

void UMetropiaWeaponHUDFeedbackWidget::ApplyFrame()
{
    const auto Frame = Feedback.Frame();
    if (IsValid(WeaponIcon))
    {
        FWidgetTransform Transform = IconTransform;
        // The icon sits inside a ScaleBox. Compensate its scale so recoil remains
        // the configured slot/UI distance regardless of source texture dimensions.
        const float IconScale = WeaponIcon->GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale();
        const float SlotScale = GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale();
        const FVector2D Direction = Settings.RecoilDirection.ContainsNaN() ? FVector2D::ZeroVector : Settings.RecoilDirection.GetSafeNormal();
        Transform.Translation += Direction * Frame.Recoil * SlotScale / FMath::Max(0.01f, IconScale);
        WeaponIcon->SetRenderTransform(Transform);
    }
    if (IsValid(AmmoText))
    {
        FWidgetTransform Transform = AmmoTransform;
        Transform.Scale *= Frame.AmmoScale;
        AmmoText->SetRenderTransform(Transform);
        AmmoText->SetColorAndOpacity(Frame.LowAmmo ? FSlateColor(Settings.LowAmmoTextColor) : AmmoColor);
    }
}

int32 UMetropiaWeaponHUDFeedbackWidget::NativePaint(const FPaintArgs& Args, const FGeometry& Geometry,
    const FSlateRect& CullingRect, FSlateWindowElementList& Elements, int32 Layer,
    const FWidgetStyle& Style, bool ParentEnabled) const
{
    Layer = Super::NativePaint(Args, Geometry, CullingRect, Elements, Layer, Style, ParentEnabled);
    const auto Frame = Feedback.Frame();
    if (Frame.Outline <= 0.f) return Layer;
    // Derived from the original 240x118 texture, with 12 transparent pixels of
    // padding per side. The unpadded silhouette matches Image_SlotBG exactly.
    const FVector2D Size = Geometry.GetLocalSize();
    const FVector2D GlowPadding(Size.X * 12.f / 240.f, Size.Y * 12.f / 118.f);
    const auto PaintGeometry = Geometry.ToPaintGeometry(Size + GlowPadding * 2.f, FSlateLayoutTransform(-GlowPadding));
    FLinearColor Color;
    switch (Frame.Effect)
    {
    case FWeaponHUDFeedbackState::EEffect::Equip: Color = Settings.EquipColor; break;
    case FWeaponHUDFeedbackState::EEffect::LowAmmo: Color = Settings.LowAmmoOutlineColor; break;
    case FWeaponHUDFeedbackState::EEffect::Spent: Color = Settings.SpentColor; break;
    case FWeaponHUDFeedbackState::EEffect::Return: Color = Settings.ReturnColor; break;
    default: return Layer;
    }
    Color.A *= Frame.Outline * Settings.OutlineOpacity * Style.GetColorAndOpacityTint().A;
    FLinearColor GlowColor = Color;
    GlowColor.A *= Settings.GlowOpacity;
    FSlateDrawElement::MakeBox(Elements, ++Layer, PaintGeometry, &GlowBrush, ESlateDrawEffect::None, GlowColor);
    FSlateDrawElement::MakeBox(Elements, ++Layer, PaintGeometry, &OutlineBrush, ESlateDrawEffect::None, Color);
    return Layer;
}

void UMetropiaWeaponHUDFeedbackWidget::RestoreTargets()
{
    if (IsValid(WeaponIcon)) WeaponIcon->SetRenderTransform(IconTransform);
    if (IsValid(AmmoText))
    {
        AmmoText->SetRenderTransform(AmmoTransform);
        AmmoText->SetColorAndOpacity(AmmoColor);
    }
}

void UMetropiaWeaponHUDFeedbackWidget::NativeDestruct()
{
    RestoreTargets();
    Feedback.Reset();
    Super::NativeDestruct();
}

