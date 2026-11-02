#include "MetropiaDamageWidgetComponent.h"

#include "BattleDamageWidget.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Slate/SGameLayerManager.h"

FVector2D UMetropiaDamageWidgetComponent::ModifyProjectedLocalPosition(const FGeometry& ViewportGeometry, const FVector2D& LocalPosition)
{
	UBattleDamageWidget* DamageWidget = Cast<UBattleDamageWidget>(GetUserWidgetObject());
	if (!IsValid(DamageWidget)) { return LocalPosition; }

	FVector2D ViewSize = ViewportGeometry.GetLocalSize();
	// Screen-layer coordinates and widget sizes are already DPI-scaled Slate
	// units. Prefer the player's own layer when split-screen is in use.
	if (ULocalPlayer* Player = GetOwnerPlayer())
	{
		if (Player->ViewportClient && Player->ViewportClient->GetGameLayerManager().IsValid())
		{
			const FVector2D PlayerSize = Player->ViewportClient->GetGameLayerManager()->GetPlayerWidgetHostGeometry(Player).GetLocalSize();
			if (PlayerSize.X > 0. && PlayerSize.Y > 0.) { ViewSize = PlayerSize; }
		}
	}
	if (ViewSize.X <= 0. || ViewSize.Y <= 0.) { return LocalPosition; }

	FVector2D LayoutSize(GetDrawSize());
	if (GetDrawAtDesiredSize())
	{
		// Refresh after changing the damage text/font, including headshot sizing.
		DamageWidget->ForceLayoutPrepass();
		const FVector2D Desired = DamageWidget->GetDesiredSize();
		if (Desired.X > 0.) { LayoutSize.X = Desired.X; }
		if (Desired.Y > 0.) { LayoutSize.Y = Desired.Y; }
	}
	const FBox2D AnimationBounds = DamageWidget->GetDamageAnimationBounds(LayoutSize, GetPivot());
	constexpr double Margin = 8.0;
	const auto ClampAxis = [](double Position, double Extent, double Min, double Max)
	{
		const double Lower = Margin - Min;
		const double Upper = Extent - Margin - Max;
		// A viewport smaller than the number cannot fully contain it. Center
		// the animation envelope instead of using inverted clamp limits.
		return Lower <= Upper ? FMath::Clamp(Position, Lower, Upper) : Extent * 0.5 - (Min + Max) * 0.5;
	};
	return FVector2D(ClampAxis(LocalPosition.X, ViewSize.X, AnimationBounds.Min.X, AnimationBounds.Max.X),
		ClampAxis(LocalPosition.Y, ViewSize.Y, AnimationBounds.Min.Y, AnimationBounds.Max.Y));
}
