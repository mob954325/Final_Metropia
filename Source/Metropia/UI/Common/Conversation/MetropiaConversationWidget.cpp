/*
* [261006] 다음 대사로 전환할 때 SFX_Cook_CoinGain 재생
* @date 2026-10-06
* [260729] 데이터테이블 기반 대화 재생 구현: SceneId 수집/재생 순서 정렬, 타이머 기반 글자 단위 타이핑
* [260729] NativeOnDeactivated 추가. 비활성화 시 타이핑 타이머를 정리한다
* [260729] SceneNum 제거. 재생 순서를 RowName 숫자 비교로 정렬한다
* @date 2026-07-29
*/

// Fill out your copyright notice in the Description page of Project Settings.


#include "MetropiaConversationWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

void UMetropiaConversationWidget::NativeDestruct()
{
	StopTypingTimer();

	Super::NativeDestruct();
}

void UMetropiaConversationWidget::NativeOnDeactivated()
{
	StopTypingTimer();

	Super::NativeOnDeactivated();
}

void UMetropiaConversationWidget::PlayScene(const FName SceneId)
{
	StopTypingTimer();
	ActiveLines.Reset();
	CurrentLineIndex = INDEX_NONE;
	CurrentScript.Reset();
	VisibleCharCount = 0.0f;

	if (!IsValid(ConversationTable))
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayScene failed. ConversationTable is not set: %s"), *SceneId.ToString());
		FinishConversation();
		return;
	}

	TArray<FName> MatchedRowNames;
	ConversationTable->ForeachRow<FConversationTableRow>(
		TEXT("MetropiaConversationWidget::PlayScene"),
		[&MatchedRowNames, SceneId](const FName& RowName, const FConversationTableRow& Row)
		{
			if (Row.SceneId == SceneId)
			{
				MatchedRowNames.Add(RowName);
			}
		});

	// 데이터테이블 첫 열은 열 이름과 무관하게 RowName으로 소비되므로 재생 순서는 RowName으로 판단한다.
	// 사전순은 10이 2보다 앞서므로 숫자로 비교하고, 숫자가 아닌 이름은 Atoi가 0이라 데이터테이블 입력 순서를 유지한다
	MatchedRowNames.StableSort([](const FName& Left, const FName& Right)
	{
		return FCString::Atoi(*Left.ToString()) < FCString::Atoi(*Right.ToString());
	});

	ActiveLines.Reserve(MatchedRowNames.Num());
	for (const FName& RowName : MatchedRowNames)
	{
		if (const FConversationTableRow* Row = ConversationTable->FindRow<FConversationTableRow>(
			RowName, TEXT("MetropiaConversationWidget::PlayScene")))
		{
			ActiveLines.Add(*Row);
		}
	}

	if (ActiveLines.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayScene found no matching row. SceneId: %s"), *SceneId.ToString());
		FinishConversation();
		return;
	}

	CurrentLineIndex = 0;
	ShowCurrentLine();
}

void UMetropiaConversationWidget::Next()
{
	if (!ActiveLines.IsValidIndex(CurrentLineIndex))
	{
		return;
	}

	// 타이핑 중에는 대사를 넘기지 않고 먼저 전문을 보여준다
	if (IsTyping())
	{
		CompleteTyping();
		return;
	}

	++CurrentLineIndex;
	if (ActiveLines.IsValidIndex(CurrentLineIndex))
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_CoinGain, FVector::ZeroVector);
		ShowCurrentLine();
		return;
	}

	FinishConversation();
}

void UMetropiaConversationWidget::SkipToEnd()
{
	if (!ActiveLines.IsValidIndex(CurrentLineIndex))
	{
		return;
	}

	FinishConversation();
}

bool UMetropiaConversationWidget::IsTyping() const
{
	return ActiveLines.IsValidIndex(CurrentLineIndex) && VisibleCharCount < CurrentScript.Len();
}

void UMetropiaConversationWidget::ShowCurrentLine()
{
	const FConversationTableRow& CurrentLine = ActiveLines[CurrentLineIndex];

	CurrentScript = CurrentLine.Script.ToString();
	VisibleCharCount = 0.0f;

	if (IsValid(TextBlock_Name))
	{
		TextBlock_Name->SetText(CurrentLine.Character);
	}

	ApplyCharacterFace(CurrentLine.CharacterFace);

	if (TypingSpeed <= 0.0f || CurrentScript.IsEmpty())
	{
		CompleteTyping();
		return;
	}

	ApplyVisibleText();
	StartTypingTimer();
}

void UMetropiaConversationWidget::StartTypingTimer()
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || World->GetTimerManager().IsTimerActive(TypingTimerHandle))
	{
		return;
	}

	World->GetTimerManager().SetTimer(
		TypingTimerHandle,
		this,
		&ThisClass::UpdateTyping,
		TypingTimerInterval,
		true);
}

void UMetropiaConversationWidget::StopTypingTimer()
{
	UWorld* World = GetWorld();
	if (IsValid(World) && TypingTimerHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(TypingTimerHandle);
	}
}

void UMetropiaConversationWidget::UpdateTyping()
{
	UWorld* World = GetWorld();
	const float DeltaTime = IsValid(World) ? World->GetDeltaSeconds() : TypingTimerInterval;

	VisibleCharCount += TypingSpeed * DeltaTime;
	if (VisibleCharCount >= CurrentScript.Len())
	{
		CompleteTyping();
		return;
	}

	ApplyVisibleText();
}

void UMetropiaConversationWidget::CompleteTyping()
{
	StopTypingTimer();

	VisibleCharCount = CurrentScript.Len();
	ApplyVisibleText();
}

void UMetropiaConversationWidget::ApplyVisibleText()
{
	if (!IsValid(TextBlock_Description))
	{
		return;
	}

	const int32 VisibleLength = FMath::Clamp(FMath::FloorToInt(VisibleCharCount), 0, CurrentScript.Len());
	TextBlock_Description->SetText(FText::FromString(CurrentScript.Left(VisibleLength)));
}

void UMetropiaConversationWidget::ApplyCharacterFace(const FName CharacterFace)
{
	if (!IsValid(Img_ChaThumbnail))
	{
		UE_LOG(LogTemp, Warning, TEXT("ApplyCharacterFace failed. Img_ChaThumbnail is not bound."));
		return;
	}

	if (CharacterFace.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("ApplyCharacterFace failed. CharacterFace is None. LineIndex: %d"), CurrentLineIndex);
		return;
	}

	const TObjectPtr<UTexture2D>* FoundTexture = CharacterFaceTextures.Find(CharacterFace);
	if (FoundTexture == nullptr || !IsValid(FoundTexture->Get()))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ApplyCharacterFace failed. Texture is not assigned for CharacterFace: %s"),
			*CharacterFace.ToString());
		return;
	}

	// bMatchSize=false: 위젯 디자이너에서 설정한 이미지 크기를 유지한다.
	Img_ChaThumbnail->SetBrushFromTexture(FoundTexture->Get(), false);
}

void UMetropiaConversationWidget::FinishConversation()
{
	StopTypingTimer();

	ActiveLines.Reset();
	CurrentLineIndex = INDEX_NONE;
	CurrentScript.Reset();
	VisibleCharCount = 0.0f;

	OnConversationFinished.Broadcast();
}
