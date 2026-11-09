/*
* [261104] 설명 텍스트 한 글자씩 출력(타자 연출), 출력 중 클릭 시 전체 표시, 클릭 안내 화살표(Optional) 추가
* [261104] 타자 사운드를 SoundId와 PlayUISound 재생으로 변경
* [261104] 설명을 RichTextBlock으로 바꾸고 미출력 글자를 투명 스타일 태그로 감싸 레이아웃 고정
* [261104] 파서가 태그를 한 줄 안에서만 닫으므로 투명 태그를 개행마다 끊어서 감싸도록 수정
* @date 2026-11-04
*/
#include "MetropiaDescriptorContent.h"

#include "Animation/WidgetAnimation.h"
#include "Components/RichTextBlock.h"
#include "Components/Widget.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

void UMetropiaDescriptorContent::SetDescriptionText(const FText& InText)
{
	if (!IsValid(TextBlock_Description))
	{
		return;
	}

	FullText = InText.ToString();
	VisibleCharCount = 0;
	ElapsedSinceLastChar = 0.f;

	// 연출을 쓰지 않거나 표시할 글자가 없으면 즉시 전체를 보여 주고 안내를 띄운다.
	if (CharacterInterval <= 0.f || FullText.IsEmpty())
	{
		bTyping = false;
		VisibleCharCount = FullText.Len();
		ApplyTypedText();
		ShowContinueIcon();
		return;
	}

	// 처음에는 모든 글자를 투명 스타일로 두어 전체 줄 폭을 미리 확보한다.
	bTyping = true;
	ApplyTypedText();
	if (IsValid(ContinueIcon))
	{
		ContinueIcon->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMetropiaDescriptorContent::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bTyping)
	{
		return;
	}

	ElapsedSinceLastChar += InDeltaTime;
	const int32 CharsToReveal = FMath::FloorToInt(ElapsedSinceLastChar / CharacterInterval);
	if (CharsToReveal <= 0)
	{
		return;
	}
	ElapsedSinceLastChar -= CharsToReveal * CharacterInterval;

	const int32 PrevCount = VisibleCharCount;
	VisibleCharCount = FMath::Min(VisibleCharCount + CharsToReveal, FullText.Len());

	// 프레임당 한 번만 재생하고, 공백·개행만 새로 나온 경우는 재생하지 않는다.
	if (!TypingSoundId.IsNone())
	{
		for (int32 Index = PrevCount; Index < VisibleCharCount; ++Index)
		{
			if (!FChar::IsWhitespace(FullText[Index]))
			{
				UMetropiaSoundFunctionLibrary::PlayUISound(this, TypingSoundId);
				break;
			}
		}
	}

	if (VisibleCharCount >= FullText.Len())
	{
		CompleteTyping();
		return;
	}

	ApplyTypedText();
}

void UMetropiaDescriptorContent::NativeOnDeactivated()
{
	bTyping = false;

	Super::NativeOnDeactivated();
}

FReply UMetropiaDescriptorContent::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 출력 중 클릭은 전체 표시만 하고 넘어가지 않는다. BP의 다음 페이지 처리는 호출하지 않는다.
	if (bTyping && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		CompleteTyping();
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

void UMetropiaDescriptorContent::CompleteTyping()
{
	bTyping = false;
	VisibleCharCount = FullText.Len();

	ApplyTypedText();
	ShowContinueIcon();
}

void UMetropiaDescriptorContent::ShowContinueIcon()
{
	if (IsValid(ContinueIcon))
	{
		ContinueIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (Anim_ContinueBlink)
	{
		// 루프 횟수 0은 무한 반복.
		PlayAnimation(Anim_ContinueBlink, 0.f, 0);
	}
}

void UMetropiaDescriptorContent::ApplyTypedText()
{
	if (!IsValid(TextBlock_Description))
	{
		return;
	}

	const int32 VisibleCount = FMath::Clamp(VisibleCharCount, 0, FullText.Len());
	FString Markup = EscapeRichText(FullText.Left(VisibleCount));

	// 남은 글자는 투명 스타일로 감싸 그대로 두어야 줄 폭과 줄바꿈 위치가 변하지 않는다.
	// 리치 텍스트 파서는 한 줄 안에서만 태그를 닫으므로 개행마다 끊어서 각각 감싼다.
	if (VisibleCount < FullText.Len() && !HiddenStyleName.IsNone())
	{
		const FString HiddenText = FullText.Mid(VisibleCount);
		const FString OpenTag = FString::Printf(TEXT("<%s>"), *HiddenStyleName.ToString());

		int32 ChunkStart = 0;
		for (int32 Index = 0; Index <= HiddenText.Len(); ++Index)
		{
			const bool bAtEnd = Index == HiddenText.Len();
			if (bAtEnd || HiddenText[Index] == TEXT('\n') || HiddenText[Index] == TEXT('\r'))
			{
				if (Index > ChunkStart)
				{
					Markup += OpenTag + EscapeRichText(HiddenText.Mid(ChunkStart, Index - ChunkStart)) + TEXT("</>");
				}
				if (!bAtEnd)
				{
					Markup.AppendChar(HiddenText[Index]);
				}
				ChunkStart = Index + 1;
			}
		}
	}

	TextBlock_Description->SetText(FText::FromString(Markup));
}

FString UMetropiaDescriptorContent::EscapeRichText(const FString& InText)
{
	FString Result = InText;
	Result.ReplaceInline(TEXT("&"), TEXT("&amp;"), ESearchCase::CaseSensitive);
	Result.ReplaceInline(TEXT("<"), TEXT("&lt;"), ESearchCase::CaseSensitive);
	Result.ReplaceInline(TEXT(">"), TEXT("&gt;"), ESearchCase::CaseSensitive);
	return Result;
}
