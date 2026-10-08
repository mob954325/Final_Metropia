/*
* [260930] 전투/영업 시작 버튼 클릭 바인딩과 레벨 이동, 영업 시작 시 커서·입력 모드 GameOnly 전환
* @date 2026-09-30
*/

#include "MetropiaGameStartSelectionWidget.h"

#include "Components/Button.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "Metropia/UI/Common/Button/MetropiaButton.h"

void UMetropiaGameStartSelectionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	BattleStart->Button->OnClicked.AddDynamic(this, &ThisClass::HandleBattleStartClicked);
	BusinessStart->Button->OnClicked.AddDynamic(this, &ThisClass::HandleBusinessStartClicked);
}

void UMetropiaGameStartSelectionWidget::ResetGameProgress()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UMetropiaGameProgressSubsystem* Progress = GameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>())
		{
			Progress->ResetProgress();
		}
	}
}

void UMetropiaGameStartSelectionWidget::HandleBattleStartClicked()
{
	if (BattleLevel.IsNull())
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("BattleStartClicked::BattleLevel Not Set!!"));
		return;
	}

	ResetGameProgress();
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, BattleLevel, true);
}

void UMetropiaGameStartSelectionWidget::HandleBusinessStartClicked()
{
	if (BusinessLevel.IsNull())
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("BusinessStartClicked::BusinessLevel Not Set!!"));
		return;
	}

	ResetGameProgress();
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, BusinessLevel, true);

	// 기존 BP 흐름 유지: 레벨 이동 후 커서를 끄고 입력 모드를 GameOnly로 전환
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController))
	{
		return;
	}

	PlayerController->bShowMouseCursor = false;
	PlayerController->bEnableMouseOverEvents = false;
	PlayerController->SetInputMode(FInputModeGameOnly());
}
