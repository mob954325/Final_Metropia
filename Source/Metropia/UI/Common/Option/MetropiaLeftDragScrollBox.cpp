/*
* [261102] 우클릭 대신 좌클릭 드래그로 ScrollBox의 스크롤 위치 변경
* @date 2026-11-02
*/
#include "MetropiaLeftDragScrollBox.h"

#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Widgets/SCompoundWidget.h"

class SMetropiaLeftDragScrollContainer final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMetropiaLeftDragScrollContainer) {}
		SLATE_ARGUMENT(UMetropiaLeftDragScrollBox*, ScrollBox)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		ScrollBox = InArgs._ScrollBox;
		ChildSlot[InArgs._Content.Widget];
	}

	virtual FReply OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!Event.IsTouchEvent() && Event.GetEffectingButton() == EKeys::LeftMouseButton && ScrollBox.IsValid())
		{
			bPendingDrag = true;
			bDragging = false;
			PressScreenPosition = Event.GetScreenSpacePosition();
			PressLocalPosition = Geometry.AbsoluteToLocal(PressScreenPosition);
			PressScrollOffset = ScrollBox->GetScrollOffset();
		}
		// 클릭을 먼저 가로채지 않아 콤보박스·체크박스가 평소처럼 동작한다.
		return FReply::Unhandled();
	}

	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!Event.IsMouseButtonDown(EKeys::LeftMouseButton))
		{
			bPendingDrag = bDragging = false;
			return HasMouseCapture() ? FReply::Handled().ReleaseMouseCapture() : FReply::Unhandled();
		}
		if (!bPendingDrag || !ScrollBox.IsValid()) return FReply::Unhandled();
		// 슬라이더나 스크롤바가 잡은 입력을 페이지 드래그로 바꾸지 않는다.
		if (!bDragging && FSlateApplication::Get().HasAnyMouseCaptor())
		{
			bPendingDrag = false;
			return FReply::Unhandled();
		}
		const FVector2D Movement = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()) - PressLocalPosition;
		const bool bHorizontal = ScrollBox->GetOrientation() == Orient_Horizontal;
		const float AxisMovement = bHorizontal ? Movement.X : Movement.Y;
		const FVector2D ScreenMovement = Event.GetScreenSpacePosition() - PressScreenPosition;
		const float AxisScreenMovement = bHorizontal ? ScreenMovement.X : ScreenMovement.Y;
		if (!bDragging)
		{
			if (FMath::Abs(AxisScreenMovement) < FSlateApplication::Get().GetDragTriggerDistance()
				|| ScrollBox->GetScrollOffsetOfEnd() <= 0.f) return FReply::Unhandled();
			bDragging = true;
			ScrollBox->EndInertialScrolling();
		}
		ScrollBox->SetScrollOffset(FMath::Clamp(PressScrollOffset - AxisMovement, 0.f, ScrollBox->GetScrollOffsetOfEnd()));
		return FReply::Handled().CaptureMouse(AsShared());
	}

	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			const bool bWasDragging = bDragging;
			bPendingDrag = bDragging = false;
			if (bWasDragging) return FReply::Handled().ReleaseMouseCapture();
		}
		return FReply::Unhandled();
	}

	virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override
	{
		bPendingDrag = bDragging = false;
		SCompoundWidget::OnMouseCaptureLost(Event);
	}

private:
	TWeakObjectPtr<UMetropiaLeftDragScrollBox> ScrollBox;
	FVector2D PressScreenPosition = FVector2D::ZeroVector;
	FVector2D PressLocalPosition = FVector2D::ZeroVector;
	float PressScrollOffset = 0.f;
	bool bPendingDrag = false;
	bool bDragging = false;
};

UMetropiaLeftDragScrollBox::UMetropiaLeftDragScrollBox(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetAllowRightClickDragScrolling(false);
}

TSharedRef<SWidget> UMetropiaLeftDragScrollBox::RebuildWidget()
{
	SetAllowRightClickDragScrolling(false);
	return SNew(SMetropiaLeftDragScrollContainer).ScrollBox(this)[Super::RebuildWidget()];
}
