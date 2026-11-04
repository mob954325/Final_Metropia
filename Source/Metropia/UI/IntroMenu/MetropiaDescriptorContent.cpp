/*
* [261104] 설명 텍스트 한 글자씩 출력(타자 연출), 출력 중 클릭 시 전체 표시, 클릭 안내 화살표(Optional) 추가
* [261104] 타자 사운드를 SoundId와 PlayUISound 재생으로 변경
* @date 2026-11-04
*/
#include "MetropiaDescriptorContent.h"

#include "Animation/WidgetAnimation.h"
#include "Components/TextBlock.h"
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
		TextBlock_Description->SetText(InText);
		ShowContinueIcon();
		return;
	}

	bTyping = true;
	TextBlock_Description->SetText(FText::GetEmpty());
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

	TextBlock_Description->SetText(FText::FromString(FullText.Left(VisibleCharCount)));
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

	if (IsValid(TextBlock_Description))
	{
		TextBlock_Description->SetText(FText::FromString(FullText));
	}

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
