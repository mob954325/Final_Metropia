/*
* [261106] Project Settings(Cursor)의 커서 크기 배율을 DPI 스케일에 곱해 적용
* [261106] 일반 화살표 커서 크기를 32x32 고정 대신 PNG 실제 크기로 설정
* @date 2026-11-06
*/
/*
* [261105] 등록되지 않은 정적 이미지 대신 동적 PNG 브러시를 사용해 흰 박스 표시 수정
* [261105] 모든 소프트웨어 커서에 동일한 DPI 스케일 계층 적용, 일반 화살표 클릭 기준점 유지
* @date 2026-11-05
*/

#include "MetropiaGameViewportClient.h"

#include "MetropiaCursorSettings.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Engine/UserInterfaceSettings.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Input/CursorReply.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"

float UMetropiaGameViewportClient::GetCursorDPIScale() const
{
	// 배율은 매 Slate 배치에서 읽으므로 Project Settings 변경이 즉시 반영된다.
	const float CursorScale = GetDefault<UMetropiaCursorSettings>()->CursorScale;
	if (!Viewport || Viewport->GetSizeXY().GetMin() <= 0)
	{
		return CursorScale;
	}
	return GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(Viewport->GetSizeXY()) * CursorScale;
}

TSharedRef<SWidget> UMetropiaGameViewportClient::GetDefaultArrowCursor()
{
	if (!DefaultArrowCursor.IsValid())
	{
		const FString CursorImagePath = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectContentDir() / TEXT("Slate/Cursors/Ujuko_Cursor.png"));
		// PNG의 실제 픽셀 크기를 사용하고, 읽기에 실패하면 기존 32x32로 표시한다.
		FVector2D CursorImageSize(32.0f, 32.0f);
		FImage CursorImage;
		if (FImageUtils::LoadImage(*CursorImagePath, CursorImage) && CursorImage.SizeX > 0 && CursorImage.SizeY > 0)
		{
			CursorImageSize = FVector2D(CursorImage.SizeX, CursorImage.SizeY);
		}
		DefaultArrowBrush = MakeShared<FSlateDynamicImageBrush>(
			FName(*CursorImagePath), CursorImageSize);
		// Slate의 커서 중심 배치에서 이미지의 (1,1) 픽셀이 마우스 위치에 오도록 이동한다.
		DefaultArrowCursor = SNew(SBox)
			.WidthOverride(CursorImageSize.X)
			.HeightOverride(CursorImageSize.Y)
			[
				SNew(SImage)
				.Image(DefaultArrowBrush.Get())
				.RenderTransform(FSlateRenderTransform(CursorImageSize * 0.5f - FVector2D(1.0f, 1.0f)))
			];
	}
	return DefaultArrowCursor.ToSharedRef();
}

TOptional<TSharedRef<SWidget>> UMetropiaGameViewportClient::MapCursor(FViewport* InViewport, const FCursorReply& CursorReply)
{
	if (!GetIsUsingSoftwareCursorWidgets() || CursorReply.GetCursorType() == EMouseCursor::None)
	{
		return Super::MapCursor(InViewport, CursorReply);
	}

	// 인벤토리의 Default 드래그/숨김 커서가 등록되어 있으면 해당 인스턴스를 우선한다.
	TOptional<TSharedRef<SWidget>> SourceCursor;
	if (CursorReply.GetCursorType() == EMouseCursor::Default && !HasSoftwareCursor(EMouseCursor::Default))
	{
		SourceCursor = GetDefaultArrowCursor();
	}
	else
	{
		SourceCursor = Super::MapCursor(InViewport, CursorReply);
	}
	if (!SourceCursor.IsSet())
	{
		return SourceCursor;
	}

	if (!ScaledCursor.IsValid() || ScaledCursorSource.Pin() != SourceCursor.GetValue())
	{
		ScaledCursorSource = SourceCursor.GetValue();
		ScaledCursor = SNew(SDPIScaler)
			.DPIScale_UObject(this, &ThisClass::GetCursorDPIScale)
			[
				SourceCursor.GetValue()
			];
	}
	// 배율 속성은 매 Slate 배치에서 평가되므로 창 크기 변경에도 마우스 입력 없이 반영된다.
	return ScaledCursor.ToSharedRef();
}
