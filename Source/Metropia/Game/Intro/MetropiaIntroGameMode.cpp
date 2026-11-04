/*
* [261103] 인트로 메뉴 진입 시 게임 진행 정보를 초기화하는 GameMode 추가
*/
// @date 2026-11-03
#include "MetropiaIntroGameMode.h"

#include "Engine/GameInstance.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"
#include "Metropia/Quest/MetropiaQuestFlowSubsystem.h"
#include "Metropia/Quest/MetropiaQuestSubsystem.h"

void AMetropiaIntroGameMode::BeginPlay()
{
	Super::BeginPlay();

	UGameInstance* OwningGameInstance = GetGameInstance();
	if (!IsValid(OwningGameInstance))
	{
		return;
	}

	// 플로우를 먼저 되돌려야 퀘스트 목록이 비워질 때 외부 제거로 보고 종료 처리하지 않는다.
	if (UMetropiaQuestFlowSubsystem* QuestFlow = OwningGameInstance->GetSubsystem<UMetropiaQuestFlowSubsystem>())
	{
		QuestFlow->ResetFlow();
	}

	if (UMetropiaQuestSubsystem* Quest = OwningGameInstance->GetSubsystem<UMetropiaQuestSubsystem>())
	{
		Quest->ResetQuestProgress();
	}

	if (UMetropiaGameProgressSubsystem* Progress = OwningGameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>())
	{
		Progress->ResetAllProgress();
	}
}
