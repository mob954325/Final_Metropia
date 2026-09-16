#include "Metropia/UI/Battle/BattleBoardInfoWidget.h"

#include "Components/TextBlock.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"

void UBattleBoardInfoWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	AMetropiaDungeonGameState* GS = Cast<AMetropiaDungeonGameState>(GetWorld()->GetGameState());
	if (GS != nullptr)
	{
		CachedGameState = GS;
		GS->OnChangeBoardRoundDelegate.AddDynamic(this, &UBattleBoardInfoWidget::UpdateCurrnetRound);
		// GS->SetCurrentRound(1); // note -> 라운드 초기화 제거 ( 이성호 : 260616 )
		GS->OnChangeBoardTimeDelegate.AddDynamic(this, &UBattleBoardInfoWidget::UpdateLeftBoardTime);
	}
}

void UBattleBoardInfoWidget::UpdateLeftBoardTime(int32 currTime)
{
	if (LeftBoardTime == nullptr || CachedGameState == nullptr)
	{
		return;
	}

	// currTime은 경과 시간이므로 남은 시간으로 변환
	const int32 leftTime = FMath::Max(0, CachedGameState->GetMaxGamePlayTime() - currTime);

	const int32 minute = leftTime / 60;
	const int32 second = leftTime % 60;

	FString timeStr = FString::Printf(TEXT("%02d : %02d"), minute, second);

	LeftBoardTime->SetText(FText::FromString(timeStr));
	LeftBoardTime->SetColorAndOpacity(FSlateColor(ResolveTimeColor(leftTime)));
}

FLinearColor UBattleBoardInfoWidget::ResolveTimeColor(int32 leftTime) const
{
	// 남은 시간 이하인 구간 중 가장 낮은 임계값(가장 위급한 단계)의 색을 선택
	const FBoardTimeColorStep* Best = nullptr;
	for (const FBoardTimeColorStep& Step : TimeColorSteps)
	{
		if (leftTime <= Step.StepTime && (!Best || Step.StepTime < Best->StepTime))
		{
			Best = &Step;
		}
	}

	return Best ? Best->TextColor : DefaultTimeColor;
}

void UBattleBoardInfoWidget::UpdateCurrnetRound(int32 currRound)
{
	if (CurrentRound != nullptr)
	{
		FString temp = FString::Printf(TEXT("Current Round : %d"), currRound);
		CurrentRound->SetText(FText::FromString(temp));
	}
}