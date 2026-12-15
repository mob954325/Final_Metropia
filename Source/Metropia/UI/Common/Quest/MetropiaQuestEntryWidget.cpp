/*
* [261118] 소지금 표시 퀘스트는 Text_Count를 표시하고 현재 소지금과 목표 금액을 출력
* @date 2026-11-18
* [261109] FadeOut 종료를 퀘스트 서브시스템 대신 엔트리 데이터의 OnFadeOutFinished로 알림
* @date 2026-11-09
* [261006] 리스트 아이템 데이터를 받아 제목/목표/카운트 텍스트 표시
* [261006] 퀘스트 완료 시 색상 비활성화, Image_Check 표시, Image_Icon 숨김 처리
* [261013] 설명 텍스트 표시 및 완료 상태 색상 적용
* [261015] COUNT에서만 수량 표시 및 재사용 항목의 Visibility 복원
* [261015] ITEM_COUNT·KILL_COUNT에서 수량 표시
* [261016] 엔트리가 목록에 추가될 때 FadeIn, 제거 직전 FadeOut 재생, FadeOut 종료를 퀘스트 서브시스템에 통지
* [261016] 완료 색상 변경 제거, FadeIn 단계 구성, 황금 하이라이트 Start/End 재생
* [261016] 하이라이트 마스크 진행량(ProgressOverride)을 C++에서 0 -> 1로 러프, 보간 시간은 디테일의 HighlightProgressTime
* [261016] 퀘스트 추가 시 HighlightEnd를 보간 시간 + HighlightEndExtraDelay 뒤에 재생(FadeIn 종료 기준 제거)
* [261016] 엔트리 추가(FadeIn 시작) 시 UI_QuestStart, 완료 처리 시 UI_QuestEnd 사운드 재생
* [261019] 하이라이트 마스크 진행량 코드 삭제, HighlightEnd 지연을 Anim_HighlightStart 길이 + HighlightEndExtraDelay로 변경
*/
// @date 2026-10-06
// @date 2026-10-13
// @date 2026-10-15
// @date 2026-10-16
// @date 2026-10-19
#include "MetropiaQuestEntryWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "MetropiaQuestEntryData.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	void ResetSlateStrikeAttribute(const TSharedRef<SWidget>& Widget)
	{
		if (Widget->GetType() == FName(TEXT("STextBlock")))
		{
			StaticCastSharedRef<STextBlock>(Widget)->SetStrikeBrush(nullptr);
			return;
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			ResetSlateStrikeAttribute(Children->GetChildAt(Index));
		}
	}

	void SetQuestStrikeBrush(UTextBlock* Text, const FSlateBrush& Brush)
	{
		// UTextBlock reuses the same brush address. Slate compares that address, so
		// explicitly change the attribute before assigning it again to refresh its style.
		// Descend through the optional text invalidation panel as well.
		if (const TSharedPtr<SWidget> Cached = Text->GetCachedWidget())
		{
			ResetSlateStrikeAttribute(Cached.ToSharedRef());
		}
		Text->SetStrikeBrush(Brush);
	}
}

UMetropiaQuestEntryWidget::UMetropiaQuestEntryWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Hard reference keeps the UI material in packaged builds without changing the widget Blueprint.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> StrikeMaterial(
		TEXT("/Game/Assets/UI/Materials/M_UI_QuestStrikeThrough4x.M_UI_QuestStrikeThrough4x"));
	StrikeThroughMaterial = StrikeMaterial.Object;
}

void UMetropiaQuestEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IsValid(Anim_FadeOut))
	{
		FWidgetAnimationDynamicEvent FadeOutFinished;
		FadeOutFinished.BindDynamic(this, &UMetropiaQuestEntryWidget::HandleFadeOutFinished);
		BindToAnimationFinished(Anim_FadeOut, FadeOutFinished);
	}
}

void UMetropiaQuestEntryWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bStrikeThroughPlaying)
	{
		StrikeThroughElapsed += InDeltaTime;
		const float Progress = StrikeThroughTime > 0.f ? FMath::Clamp(StrikeThroughElapsed / StrikeThroughTime, 0.f, 1.f) : 1.f;
		SetStrikeThroughProgress(Progress);
		bStrikeThroughPlaying = Progress < 1.f;
	}

	// 퀘스트가 추가되어 시작한 하이라이트는 Anim_HighlightStart 길이 + HighlightEndExtraDelay가 지나면 사라진다.
	if (HighlightEndDelay >= 0.f)
	{
		HighlightEndDelay -= InDeltaTime;
		if (HighlightEndDelay < 0.f)
		{
			PlayHighlightEnd();
		}
	}
}

void UMetropiaQuestEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 목록에 추가되어 구성되는 시점이다. 아이템 설정이 먼저 와서 예약된 FadeIn이 있으면 지금 재생한다.
	bConstructed = true;
	TryPlayFadeIn();
}

void UMetropiaQuestEntryWidget::NativeDestruct()
{
	bConstructed = false;
	Super::NativeDestruct();
}

void UMetropiaQuestEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	UMetropiaQuestEntryData* EntryData = Cast<UMetropiaQuestEntryData>(ListItemObject);
	if (!IsValid(EntryData))
	{
		return;
	}

	if (BoundData.Get() != EntryData)
	{
		UnbindData();
		// 풀링된 엔트리가 다른 퀘스트로 재사용되면 이전 퀘스트의 연출은 이어가지 않는다.
		ResetPresentation();
		BoundData = EntryData;
		BoundQuestId = EntryData->QuestId;
		// 이미 완료된 퀘스트를 처음 받는 것은 완료 순간이 아니므로 완료 하이라이트를 재생하지 않는다.
		bPrevCompleted = EntryData->bCompleted;
		DataChangedHandle = EntryData->OnChanged.AddUObject(this, &UMetropiaQuestEntryWidget::RefreshFromData);
	}

	RefreshFromData();
}

void UMetropiaQuestEntryWidget::NativeOnEntryReleased()
{
	IUserObjectListEntry::NativeOnEntryReleased();

	// 목록에서 빠진 엔트리는 데이터 변경을 더 받지 않고 다음 사용을 위해 연출 상태를 비운다.
	UnbindData();
	ResetPresentation();
}

void UMetropiaQuestEntryWidget::UnbindData()
{
	if (UMetropiaQuestEntryData* Data = BoundData.Get())
	{
		Data->OnChanged.Remove(DataChangedHandle);
	}
	DataChangedHandle.Reset();
	BoundData.Reset();
}

void UMetropiaQuestEntryWidget::ResetPresentation()
{
	// 멈춘 애니메이션의 종료 콜백이 퀘스트 제거나 하이라이트를 일으키지 않도록 상태를 먼저 비운다.
	bFadeOutPlaying = false;
	bPendingFadeIn = false;
	bHighlightVisible = false;
	bHighlightHeld = false;
	HighlightEndDelay = -1.f;
	StopAllAnimations();
	ClearStrikeThrough();
	SetContentOpacity(1.f);
	SetRootOpacity(1.f);
	// 배경을 투명으로 되돌린다. 하이라이트 시작 애니메이션이 투명도를 1로 올리며 Scale을 키운다.
	if (IsValid(RetainerBox_Highlight))
	{
		RetainerBox_Highlight->SetRenderOpacity(0.f);
	}
}

void UMetropiaQuestEntryWidget::ClearStrikeThrough()
{
	bStrikeThroughPlaying = false;
	bStrikeThroughApplied = false;
	StrikeThroughElapsed = 0.f;
	SetStrikeThroughProgress(0.f);
	for (UTextBlock* Text : {Text_Title.Get(), Text_Description.Get(), Text_Objective.Get(), Text_Count.Get()})
	{
		if (IsValid(Text))
		{
			SetQuestStrikeBrush(Text, FSlateBrush());
			if (const EWidgetClipping* OriginalClipping = StrikeThroughOriginalClipping.Find(Text))
			{
				Text->SetClipping(*OriginalClipping);
			}
		}
	}
	StrikeThroughOriginalClipping.Reset();
}

void UMetropiaQuestEntryWidget::RefreshFromData()
{
	UMetropiaQuestEntryData* EntryData = BoundData.Get();
	if (!IsValid(EntryData))
	{
		return;
	}

	Text_Title->SetText(EntryData->Title);
	Text_Description->SetText(EntryData->Description);
	Text_Objective->SetText(EntryData->Objective);
	const bool bShowCount = EntryData->bMoneyView ||
		EntryData->CompleteType == EMetropiaQuestCompleteType::ITEM_COUNT ||
		EntryData->CompleteType == EMetropiaQuestCompleteType::KILL_COUNT;
	Text_Count->SetVisibility(bShowCount ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bShowCount)
	{
		const int32 Current = EntryData->bMoneyView ? EntryData->CurrentMoney : EntryData->CurrentCount;
		const int32 Target = EntryData->bMoneyView ? EntryData->TargetMoney : EntryData->Count;
		Text_Count->SetText(FText::Format(NSLOCTEXT("MetropiaQuest", "QuestCount", "( {0} / {1} )"), Current, Target));
	}

	ApplyCompletionState(EntryData->bCompleted);
	RefreshStrikeThrough(EntryData->bCompleted);

	// 미완료 → 완료로 바뀐 순간 하이라이트를 즉시 시작한다. 다음 FadeOut까지 유지된다.
	if (EntryData->bCompleted && !bPrevCompleted && !EntryData->bFadingOut && bConstructed)
	{
		if (!QuestEndSoundId.IsNone())
		{
			UMetropiaSoundFunctionLibrary::PlayUISound(this, QuestEndSoundId);
		}
		PlayHighlightStart(true);
	}
	bPrevCompleted = EntryData->bCompleted;

	ApplyFadeState(EntryData);
}

void UMetropiaQuestEntryWidget::SetStrikeThroughProgress(float Progress)
{
	if (IsValid(StrikeThroughDynamicMaterial))
	{
		StrikeThroughDynamicMaterial->SetScalarParameterValue(TEXT("StrikeProgress"), FMath::Clamp(Progress, 0.f, 1.f));
		// Scalar material changes do not invalidate Slate's cached draw automatically.
		for (UTextBlock* Text : {Text_Description.Get(), Text_Objective.Get(), Text_Count.Get()})
		{
			if (IsValid(Text) && Text->GetCachedWidget().IsValid())
			{
				Text->GetCachedWidget()->Invalidate(EInvalidateWidgetReason::Paint);
			}
		}
	}
}

void UMetropiaQuestEntryWidget::RefreshStrikeThrough(bool bCompleted)
{
	if (!bCompleted)
	{
		if (bStrikeThroughApplied)
		{
			ClearStrikeThrough();
		}
		return;
	}
	if (bStrikeThroughApplied || !IsValid(StrikeThroughMaterial))
	{
		return;
	}
	if (!IsValid(StrikeThroughDynamicMaterial))
	{
		StrikeThroughDynamicMaterial = UMaterialInstanceDynamic::Create(StrikeThroughMaterial, this);
	}
	if (!IsValid(StrikeThroughDynamicMaterial))
	{
		return;
	}

	bStrikeThroughApplied = true;
	StrikeThroughElapsed = 0.f;
	// A completed item coming back into view must show a finished strike, without replaying.
	bStrikeThroughPlaying = !bPrevCompleted && StrikeThroughTime > 0.f;
	SetStrikeThroughProgress(bStrikeThroughPlaying ? 0.f : 1.f);
	FSlateBrush StrikeBrush;
	StrikeBrush.SetResourceObject(StrikeThroughDynamicMaterial);
	StrikeBrush.DrawAs = ESlateBrushDrawType::Image;
	StrikeBrush.ImageSize = FVector2D(1.f, 1.f);
	// The title remains readable without a strike; only quest details are crossed out.
	for (UTextBlock* Text : {Text_Description.Get(), Text_Objective.Get(), Text_Count.Get()})
	{
		if (IsValid(Text))
		{
			StrikeThroughOriginalClipping.Add(Text, Text->GetClipping());
			SetQuestStrikeBrush(Text, StrikeBrush);
			// Native strikes already use each shaped line's bounds. Also clip at the widget
			// boundary for constrained/ellipsis text, including text that is resized later.
			Text->SetClipping(EWidgetClipping::ClipToBounds);
		}
	}
}

void UMetropiaQuestEntryWidget::ApplyCompletionState(bool bCompleted)
{
	Image_Icon->SetVisibility(bCompleted ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
	Image_Check->SetVisibility(bCompleted ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
}

void UMetropiaQuestEntryWidget::ApplyFadeState(UMetropiaQuestEntryData* EntryData)
{
	if (EntryData->bFadingOut)
	{
		// 목록이 갱신되어도 FadeOut 중인 연출은 끊지 않고, 끝난 퀘스트는 투명하게 둔다.
		if (!IsValid(Anim_FadeOut) || !IsAnimationPlaying(Anim_FadeOut))
		{
			SetRootOpacity(0.f);
		}
		return;
	}

	if (EntryData->bPlayFadeIn)
	{
		// 데이터는 한 번만 FadeIn을 요청한다. 이 엔트리가 예약을 이어받아 구성되는 시점에 재생한다.
		EntryData->bPlayFadeIn = false;
		bPendingFadeIn = true;
	}

	if (bPendingFadeIn)
	{
		// 재생되기 전에 한 프레임이라도 보이지 않도록 내용을 투명으로 시작한다.
		SetRootOpacity(1.f);
		SetContentOpacity(0.f);
		TryPlayFadeIn();
		return;
	}

	if (!IsValid(Anim_FadeIn) || !IsAnimationPlaying(Anim_FadeIn))
	{
		SetContentOpacity(1.f);
		SetRootOpacity(1.f);
	}
}

void UMetropiaQuestEntryWidget::TryPlayFadeIn()
{
	if (!bPendingFadeIn || !bConstructed)
	{
		return;
	}

	bPendingFadeIn = false;
	// 엔트리가 목록에 추가되는 순간의 사운드. FadeIn 애니메이션 유무와 관계없이 재생한다.
	if (!QuestStartSoundId.IsNone())
	{
		UMetropiaSoundFunctionLibrary::PlayUISound(this, QuestStartSoundId);
	}
	if (!IsValid(Anim_FadeIn))
	{
		SetContentOpacity(1.f);
		return;
	}

	PlayAnimation(Anim_FadeIn);
	PlayHighlightStart(false);
}

void UMetropiaQuestEntryWidget::PlayHighlightStart(bool bHold)
{
	if (bHold)
	{
		bHighlightHeld = true;
	}

	bHighlightVisible = true;
	// 퀘스트 추가로 시작했으면 Start 애니메이션 길이 + HighlightEndExtraDelay 뒤에 End를 재생한다. 완료로 유지하는 하이라이트는 FadeOut까지 남긴다.
	const float StartLength = IsValid(Anim_HighlightStart) ? Anim_HighlightStart->GetEndTime() - Anim_HighlightStart->GetStartTime() : 0.f;
	HighlightEndDelay = bHold ? -1.f : StartLength + HighlightEndExtraDelay;
	if (IsValid(Anim_HighlightEnd))
	{
		StopAnimation(Anim_HighlightEnd);
	}

	if (IsValid(Anim_HighlightStart))
	{
		PlayAnimation(Anim_HighlightStart);
	}
	else if (IsValid(RetainerBox_Highlight))
	{
		RetainerBox_Highlight->SetRenderOpacity(1.f);
	}
}

void UMetropiaQuestEntryWidget::PlayHighlightEnd()
{
	bHighlightHeld = false;
	HighlightEndDelay = -1.f;
	if (!bHighlightVisible || !IsValid(Anim_HighlightEnd))
	{
		return;
	}

	bHighlightVisible = false;
	if (IsValid(Anim_HighlightStart))
	{
		StopAnimation(Anim_HighlightStart);
	}
	PlayAnimation(Anim_HighlightEnd);
}

void UMetropiaQuestEntryWidget::SetRootOpacity(float Opacity)
{
	if (IsValid(Vertical_Root))
	{
		Vertical_Root->SetRenderOpacity(Opacity);
	}
}

void UMetropiaQuestEntryWidget::SetContentOpacity(float Opacity)
{
	for (UWidget* Row : {Horizontal_Title.Get(), Horizontal_Description.Get(), Horizontal_Objective.Get()})
	{
		if (IsValid(Row))
		{
			Row->SetRenderOpacity(Opacity);
		}
	}
}

void UMetropiaQuestEntryWidget::PlayFadeOut()
{
	if (!IsValid(Anim_FadeOut))
	{
		PlayHighlightEnd();
		HandleFadeOutFinished();
		return;
	}

	bFadeOutPlaying = true;
	bPendingFadeIn = false;
	if (IsValid(Anim_FadeIn))
	{
		StopAnimation(Anim_FadeIn);
	}
	PlayAnimation(Anim_FadeOut);
	// FadeOut과 함께 하이라이트도 사라진다.
	PlayHighlightEnd();
}

void UMetropiaQuestEntryWidget::HandleFadeOutFinished()
{
	// 재사용으로 멈춘 애니메이션의 종료 콜백이면 퀘스트를 제거하지 않는다.
	if (!bFadeOutPlaying && IsValid(Anim_FadeOut))
	{
		return;
	}
	bFadeOutPlaying = false;
	if (UMetropiaQuestEntryData* Data = BoundData.Get())
	{
		Data->OnFadeOutFinished.Broadcast(BoundQuestId);
	}
}
