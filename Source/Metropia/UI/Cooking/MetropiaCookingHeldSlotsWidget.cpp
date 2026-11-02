/*
* [261028] 아이템 GameplayTag와 공통 DataAsset으로 주문·소지 슬롯 배경색 통일
* @date 2026-10-28
*/

/*
* [261021] 머리 위 재료 소지 패널(3칸) 칸 채움 애니메이션 (KAN-1021, KAN-1022, KAN-1023)
* @date 2026-10-21
*/

#include "MetropiaCookingHeldSlotsWidget.h"

#include "Algo/AnyOf.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "MetropiaItemBackgroundColorDataAsset.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"

void UMetropiaCookingHeldSlotsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 위젯 트리 없이 매 프레임 직접 그리므로 캐시하지 않는다.
	ForceVolatile(true);

	// 게임플레이 태그는 CDO 생성 시점에 아직 준비되지 않을 수 있어 여기서 기본값을 채운다.
	if (!NoriItemType.IsValid())
	{
		NoriItemType = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Ingredients.Kimbap"), false);
	}
	if (!FoodRootItemType.IsValid())
	{
		FoodRootItemType = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Foods"), false);
	}
	if (NoriItemClass.IsNull())
	{
		NoriItemClass = TSoftClassPtr<AActor>(FSoftObjectPath(TEXT("/Game/Blueprints/Cooking/Items/BP_Ingredient_Kimbap.BP_Ingredient_Kimbap_C")));
	}

	GhostIcon = GhostIconOverride;
	if (!GhostIcon)
	{
		if (UClass* NoriClass = NoriItemClass.LoadSynchronous())
		{
			GhostIcon = UMetropiaBlueprintFunctionLibrary::FindCatalogIconFromActorClass(NoriClass);
		}
	}

	if (!bInitialized)
	{
		RefreshActive(GetNow(), false);
	}
}

void UMetropiaCookingHeldSlotsWidget::SetItemBackgroundColors(UMetropiaItemBackgroundColorDataAsset* InColors)
{
	ItemBackgroundColors = InColors;
	InvalidateLayoutAndVolatility();
}

FLinearColor UMetropiaCookingHeldSlotsWidget::GetItemBackgroundColor(const FGameplayTag ItemType) const
{
	return IsValid(ItemBackgroundColors) ? ItemBackgroundColors->GetBackgroundColor(ItemType) : FLinearColor::White;
}

FVector2D UMetropiaCookingHeldSlotsWidget::GetPanelSize() const
{
	return PanelSize * LayoutScale;
}

double UMetropiaCookingHeldSlotsWidget::GetNow() const
{
	// 게임 시간 기준. 일시정지하면 멈춘다(명세서 8장).
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

void UMetropiaCookingHeldSlotsWidget::SetHeldItems(const TArray<FMetropiaHeldSlotItem>& Items)
{
	const double Now = GetNow();
	const bool bAnimate = bInitialized;
	bInitialized = true;

	// 김밥(완성 음식)을 들면 패널을 숨기고 아이콘만 그린다. 칸은 연출 없이 비운다.
	FoodIcon = nullptr;
	for (const FMetropiaHeldSlotItem& Item : Items)
	{
		if (FoodRootItemType.IsValid() && Item.ItemType.MatchesTag(FoodRootItemType))
		{
			FoodIcon = Item.Icon;
			break;
		}
	}
	if (FoodIcon)
	{
		for (FSlotState& SlotState : Slots)
		{
			SlotState = FSlotState();
		}
		RefreshActive(Now, false);
		return;
	}

	// 1) 더 이상 들고 있지 않은 칸을 비운다(그 칸에서 바로 사라진다).
	for (FSlotState& SlotState : Slots)
	{
		if (!SlotState.IsFilled())
		{
			continue;
		}
		const bool bStillHeld = Items.ContainsByPredicate([&SlotState](const FMetropiaHeldSlotItem& Item)
		{
			return Item.Key == SlotState.Key;
		});
		if (!bStillHeld)
		{
			SlotState.RemovedIcon = bAnimate ? SlotState.Icon : nullptr;
			SlotState.RemovedItemType = SlotState.ItemType;
			SlotState.ItemType = FGameplayTag();
			SlotState.RemoveTime = Now;
			SlotState.Key.Reset();
			SlotState.Icon = nullptr;
			SlotState.bActive = false;
		}
	}

	// 2) 새로 집은 아이템을 넣는다. 김은 칸 1, 나머지는 칸 2·3 중 가장 왼쪽 빈 칸. 이미 있는 아이템은 자리를 유지한다.
	bool bFilledAny = false;
	for (const FMetropiaHeldSlotItem& Item : Items)
	{
		const bool bAlreadyPlaced = Algo::AnyOf(Slots, [&Item](const FSlotState& SlotState) { return SlotState.Key == Item.Key; });
		if (bAlreadyPlaced)
		{
			continue;
		}

		const bool bNori = NoriItemType.IsValid() && Item.ItemType.MatchesTagExact(NoriItemType);
		int32 Target = INDEX_NONE;
		if (bNori)
		{
			Target = Slots[0].IsFilled() ? INDEX_NONE : 0;
		}
		else
		{
			for (int32 Index = 1; Index < SlotCount; ++Index)
			{
				if (!Slots[Index].IsFilled())
				{
					Target = Index;
					break;
				}
			}
		}
		if (Target == INDEX_NONE)
		{
			continue; // 소지 규칙상 오지 않는 경우(같은 칸이 이미 참)
		}

		FSlotState& SlotState = Slots[Target];
		SlotState.Key = Item.Key;
		SlotState.ItemType = Item.ItemType;
		SlotState.Icon = Item.Icon;
		SlotState.bNori = bNori;
		SlotState.FillTime = bAnimate ? Now : -1000.0;
		SlotState.RemovedIcon = nullptr;
		SlotState.RemovedItemType = FGameplayTag();
		SlotState.bActive = false; // 채워지는 순간 회전은 즉시 꺼진다
		bFilledAny = true;
	}

	RefreshActive(Now, bAnimate && bFilledAny);
}

void UMetropiaCookingHeldSlotsWidget::RefreshActive(const double Now, const bool bDelay)
{
	int32 ActiveIndex = INDEX_NONE;
	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		if (!Slots[Index].IsFilled())
		{
			ActiveIndex = Index;
			break;
		}
	}

	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		FSlotState& SlotState = Slots[Index];
		const bool bShouldBeActive = !SlotState.IsFilled() && (bRotateAllEmpty || Index == ActiveIndex);
		if (bShouldBeActive && !SlotState.bActive)
		{
			SlotState.bActive = true;
			// 칸이 채워진 직후라면 next_active_delay 뒤에 다음 칸이 회전을 시작한다.
			SlotState.ActiveSince = Now + (bDelay ? NextActiveDelay : 0.0);
		}
		else if (!bShouldBeActive)
		{
			SlotState.bActive = false;
		}
	}
}

FVector2D UMetropiaCookingHeldSlotsWidget::SlotPos(const int32 Index) const
{
	const float X = SlotOffsetX.IsValidIndex(Index) ? SlotOffsetX[Index] : 0.f;
	return FVector2D(X, SlotOffsetY) * LayoutScale;
}

int32 UMetropiaCookingHeldSlotsWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, const bool bParentEnabled) const
{
	const int32 BaseLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const double Now = GetNow();
	const float S = LayoutScale;
	const FVector2D Panel = GetPanelSize();

	// 김밥 소지: 패널 없이 아이콘만
	if (FoodIcon)
	{
		const FVector2D Center(Panel.X * 0.5f, Panel.Y * 0.5f);
		PaintIcon(AllottedGeometry, OutDrawElements, BaseLayer + 1, FoodIcon, Center, SlotSize.Y * S * FoodIconFill, 1.f);
		return BaseLayer + 1;
	}

	// 패널: 그림자, 바깥 회색, 안쪽 회색
	PaintBox(AllottedGeometry, OutDrawElements, BaseLayer + 1, FVector2D(0.f, 8.f * S), Panel, FLinearColor(0.f, 0.f, 0.f, 0.25f));
	PaintBox(AllottedGeometry, OutDrawElements, BaseLayer + 2, FVector2D::ZeroVector, Panel, PanelOuterColor);
	const float Inset = PanelInnerInset * S;
	PaintBox(AllottedGeometry, OutDrawElements, BaseLayer + 2, FVector2D(Inset, Inset), Panel - FVector2D(Inset * 2.f), PanelInnerColor);

	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		PaintSlot(Index, AllottedGeometry, OutDrawElements, BaseLayer + 3, Now);
	}
	return BaseLayer + 6;
}

void UMetropiaCookingHeldSlotsWidget::PaintSlot(const int32 Index, const FGeometry& Geometry, FSlateWindowElementList& Out,
	const int32 LayerId, const double Now) const
{
	const FSlotState& SlotState = Slots[Index];
	const float S = LayoutScale;
	const FVector2D Pos = SlotPos(Index);
	const FVector2D Size = SlotSize * S;
	const FVector2D Center = Pos + Size * 0.5f;
	const float IconSize = FMath::Min(Size.X, Size.Y) * IconFill;

	if (SlotState.IsFilled())
	{
		const double Elapsed = Now - SlotState.FillTime;
		const float Flash = FMath::Clamp(1.f - static_cast<float>(Elapsed / FMath::Max(FillFlashTime, KINDA_SMALL_NUMBER)), 0.f, 1.f);
		PaintBox(Geometry, Out, LayerId, Pos, Size, GetItemBackgroundColor(SlotState.ItemType));
		PaintSolidRect(Geometry, Out, LayerId + 2, Pos, Size, (FilledBorderWidth + 2.f * Flash) * S,
			FMath::Lerp(FilledBorderColor, FlashColor, Flash));

		// 한 번 커졌다 돌아온다
		const float PopT = FMath::Clamp(static_cast<float>(Elapsed / FMath::Max(FillPopTime, KINDA_SMALL_NUMBER)), 0.f, 1.f);
		const float Pop = 1.f + (FillPopScale - 1.f) * FMath::Sin(PI * PopT);
		// 김 칸은 반투명 아이콘이 불투명해진다
		const float Alpha = SlotState.bNori
			? FMath::Lerp(GhostAlpha, 1.f, FMath::Clamp(static_cast<float>(Elapsed / FMath::Max(FillFadeTime, KINDA_SMALL_NUMBER)), 0.f, 1.f))
			: 1.f;
		PaintIcon(Geometry, Out, LayerId + 1, SlotState.Icon, Center, IconSize * Pop, Alpha);
		return;
	}

	// 빈 칸: 칸 1은 반투명 김 아이콘
	if (Index == 0 && GhostIcon)
	{
		float Ghost = GhostAlpha;
		if (bGhostPulse)
		{
			Ghost = GhostAlpha + 0.15f * FMath::Sin(static_cast<float>(Now) / 0.26f);
		}
		PaintIcon(Geometry, Out, LayerId + 1, GhostIcon, Center, IconSize, Ghost);
	}

	// 비워지는 중: 배경과 아이콘이 그 자리에서 사라진다
	const float RemoveFade = FMath::Clamp(1.f - static_cast<float>((Now - SlotState.RemoveTime) / FMath::Max(RemoveFadeTime, KINDA_SMALL_NUMBER)), 0.f, 1.f);
	if (SlotState.RemovedIcon && RemoveFade > 0.f)
	{
		FLinearColor Fill = GetItemBackgroundColor(SlotState.RemovedItemType);
		Fill.A *= RemoveFade;
		PaintBox(Geometry, Out, LayerId, Pos, Size, Fill);
		PaintIcon(Geometry, Out, LayerId + 1, SlotState.RemovedIcon, Center, IconSize, RemoveFade);
	}

	// 점선 테두리
	float Thickness = EmptyBorderWidth * S;
	float Phase = 0.f;
	FLinearColor Color = DashColor;
	if (SlotState.bActive)
	{
		const bool bRotating = Now >= SlotState.ActiveSince;
		Color.A = bRotating ? ActiveWaitingPendingAlpha.X : ActiveWaitingPendingAlpha.Y;
		if (bRotating && !bReduceMotion)
		{
			Phase = static_cast<float>((Now - SlotState.ActiveSince) * SlotDashSpeed) * S;
		}
		if (bReduceMotion)
		{
			Thickness = FilledBorderWidth * S;
		}
	}
	else
	{
		Color.A = ActiveWaitingPendingAlpha.Z;
	}
	PaintDashedRect(Geometry, Out, LayerId + 2, Pos, Size, Thickness, Phase, Color);
}

void UMetropiaCookingHeldSlotsWidget::PaintDashedRect(const FGeometry& Geometry, FSlateWindowElementList& Out, const int32 LayerId,
	const FVector2D& Pos, const FVector2D& Size, const float Thickness, const float Phase, const FLinearColor& Color) const
{
	// 왼쪽 위에서 시작해 시계 방향(위 → 오른쪽 → 아래 → 왼쪽)으로 둘레를 따라간다. Phase가 커지면 점선이 시계 방향으로 움직인다.
	const FVector2f Corners[5] = {
		FVector2f(Pos.X, Pos.Y), FVector2f(Pos.X + Size.X, Pos.Y), FVector2f(Pos.X + Size.X, Pos.Y + Size.Y),
		FVector2f(Pos.X, Pos.Y + Size.Y), FVector2f(Pos.X, Pos.Y) };
	const float EdgeLength[4] = { static_cast<float>(Size.X), static_cast<float>(Size.Y), static_cast<float>(Size.X), static_cast<float>(Size.Y) };
	const float Perimeter = 2.f * static_cast<float>(Size.X + Size.Y);
	const float Dash = FMath::Max(SlotDashLength * LayoutScale, 1.f);
	const float Period = Dash + FMath::Max(SlotDashGap * LayoutScale, 0.5f);

	auto PointAt = [&](float Distance) -> FVector2f
	{
		for (int32 Edge = 0; Edge < 4; ++Edge)
		{
			if (Distance <= EdgeLength[Edge] || Edge == 3)
			{
				const float Alpha = EdgeLength[Edge] > 0.f ? FMath::Clamp(Distance / EdgeLength[Edge], 0.f, 1.f) : 0.f;
				return FMath::Lerp(Corners[Edge], Corners[Edge + 1], Alpha);
			}
			Distance -= EdgeLength[Edge];
		}
		return Corners[0];
	};
	auto CornerDistance = [&](int32 Corner) -> float
	{
		float Distance = 0.f;
		for (int32 Edge = 0; Edge < Corner; ++Edge)
		{
			Distance += EdgeLength[Edge];
		}
		return Distance;
	};

	const float Offset = FMath::Fmod(Phase, Period) - Period;
	TArray<FVector2f> Points;
	for (float Start = Offset; Start < Perimeter; Start += Period)
	{
		const float A = FMath::Max(Start, 0.f);
		const float B = FMath::Min(Start + Dash, Perimeter);
		if (B <= A)
		{
			continue;
		}
		// 모서리를 지나는 조각은 꺾인 선으로 그린다
		Points.Reset();
		Points.Add(PointAt(A));
		for (int32 Corner = 1; Corner < 4; ++Corner)
		{
			const float CornerAt = CornerDistance(Corner);
			if (CornerAt > A && CornerAt < B)
			{
				Points.Add(Corners[Corner]);
			}
		}
		Points.Add(PointAt(B));
		FSlateDrawElement::MakeLines(Out, LayerId, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, Thickness);
	}
}

void UMetropiaCookingHeldSlotsWidget::PaintSolidRect(const FGeometry& Geometry, FSlateWindowElementList& Out, const int32 LayerId,
	const FVector2D& Pos, const FVector2D& Size, const float Thickness, const FLinearColor& Color) const
{
	TArray<FVector2f> Points = {
		FVector2f(Pos.X, Pos.Y), FVector2f(Pos.X + Size.X, Pos.Y), FVector2f(Pos.X + Size.X, Pos.Y + Size.Y),
		FVector2f(Pos.X, Pos.Y + Size.Y), FVector2f(Pos.X, Pos.Y) };
	FSlateDrawElement::MakeLines(Out, LayerId, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, Thickness);
}

void UMetropiaCookingHeldSlotsWidget::PaintBox(const FGeometry& Geometry, FSlateWindowElementList& Out, const int32 LayerId,
	const FVector2D& Pos, const FVector2D& Size, const FLinearColor& Color) const
{
	FSlateDrawElement::MakeBox(Out, LayerId,
		Geometry.ToPaintGeometry(FVector2f(Size), FSlateLayoutTransform(FVector2f(Pos))),
		FAppStyle::GetBrush("WhiteBrush"), ESlateDrawEffect::None, Color);
}

void UMetropiaCookingHeldSlotsWidget::PaintIcon(const FGeometry& Geometry, FSlateWindowElementList& Out, const int32 LayerId,
	UTexture2D* Texture, const FVector2D& Center, const float Size, const float Alpha) const
{
	if (!Texture || Alpha <= 0.f || Size <= 0.f)
	{
		return;
	}
	FSlateBrush* Brush = IconBrushes.Find(Texture);
	if (!Brush)
	{
		Brush = &IconBrushes.Add(Texture);
		Brush->DrawAs = ESlateBrushDrawType::Image;
		Brush->SetResourceObject(Texture);
	}
	Brush->ImageSize = FVector2D(Size, Size);
	const FVector2D TopLeft = Center - FVector2D(Size * 0.5f);
	FSlateDrawElement::MakeBox(Out, LayerId,
		Geometry.ToPaintGeometry(FVector2f(Size, Size), FSlateLayoutTransform(FVector2f(TopLeft))),
		Brush, ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Alpha));
}
