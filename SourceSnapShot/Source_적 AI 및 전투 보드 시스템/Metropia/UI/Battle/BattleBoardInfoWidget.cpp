#include "Metropia/UI/Battle/BattleBoardInfoWidget.h"

#include "Components/TextBlock.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"

void UBattleBoardInfoWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	AMetropiaDungeonGameState* GS = Cast<AMetropiaDungeonGameState>(GetWorld()->GetGameState());
	if (GS != nullptr)
	{
		GS->OnChangeBoardRoundDelegate.AddDynamic(this, &UBattleBoardInfoWidget::UpdateCurrnetRound);
		// GS->SetCurrentRound(1); // note -> 라운드 초기화 제거 ( 이성호 : 260616 )		
		GS->OnChangeBoardTimeDelegate.AddDynamic(this, &UBattleBoardInfoWidget::UpdateLeftBoardTime);
	}
}

void UBattleBoardInfoWidget::UpdateLeftBoardTime(int32 currTime)
{
	if (LeftBoardTime != nullptr)
	{
		int minute = currTime / 60;
		int second = currTime % 60;

		FString timeStr = FString::Printf(TEXT("%02d : %02d"), minute, second);

		LeftBoardTime->SetText(FText::FromString(timeStr));
	}
}

void UBattleBoardInfoWidget::UpdateCurrnetRound(int32 currRound)
{
	if (CurrentRound != nullptr)
	{
		FString temp = FString::Printf(TEXT("Current Round : %d"), currRound);
		CurrentRound->SetText(FText::FromString(temp));
	}
}