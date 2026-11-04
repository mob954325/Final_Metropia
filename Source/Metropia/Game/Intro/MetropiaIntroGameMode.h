/*
* [261103] 인트로 메뉴 진입 시 게임 진행 정보를 초기화하는 GameMode 추가
*/
// @date 2026-11-03
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MetropiaIntroGameMode.generated.h"

/**
 * @brief 인트로 메뉴 레벨의 GameMode
 * @details 레벨이 시작되면 퀘스트 플로우, 퀘스트 진행 목록, 게임 진행 서브시스템을 직접 불러 모두 초기화한다.
 *			서브시스템끼리 서로 구독하지 않으며, 초기화 순서와 대상은 이 GameMode가 정한다.
 *			IntroMenu 레벨이 사용하는 BP_TitleGameMode의 부모 클래스로 지정한다.
 */
UCLASS()
class METROPIA_API AMetropiaIntroGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
};
