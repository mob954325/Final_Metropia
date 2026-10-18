/*
* [261015] 몬스터 정보 DataTable을 지정하는 프로젝트 세팅 추가
*/
// @date 2026-10-15
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaMonsterInfoSettings.generated.h"

class UDataTable;

/**
 * @brief 몬스터 정보 세팅 클래스
 * @details 프로젝트 세팅에서 몬스터 BP별 식별 태그 DataTable을 지정한다.
 */
UCLASS(Config=Game, DefaultConfig)
class METROPIA_API UMetropiaMonsterInfoSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// 행 구조체는 FMetropiaMonsterInfoTableRow. 미지정이면 BP 기본값의 MonsterTag를 그대로 쓴다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Monster")
	TSoftObjectPtr<UDataTable> MonsterInfoTable;
};
