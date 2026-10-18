/*
* [261015] 시작 시 몬스터 정보 DT를 읽어 BP CDO의 MonsterTag를 덮어쓰는 서브시스템 추가
*/
// @date 2026-10-15
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaMonsterInfoSubsystem.generated.h"

/**
 * @brief 몬스터 식별 태그를 DT 기준으로 맞추는 게임 인스턴스 서브시스템
 * @details Initialize에서 MonsterInfoSettings의 DT 행마다 MonsterClass를 로드하고 CDO의 MonsterTag를 덮어쓴다.
 *			이미 생성된 인스턴스는 갱신되지 않으므로, 태그를 읽을 때는 AMetropiaEnemyCharacterBase::GetMonsterTag(CDO 값)를 사용한다.
 *			PIE에서는 에디터에 로드된 BP의 기본값도 DT 값으로 바뀐다.
 */
UCLASS()
class METROPIA_API UMetropiaMonsterInfoSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
};
