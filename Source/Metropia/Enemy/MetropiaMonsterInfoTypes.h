/*
* [261015] 몬스터 BP별 식별 GameplayTag를 정의하는 DataTable 행 추가
*/
// @date 2026-10-15
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "MetropiaMonsterInfoTypes.generated.h"

class AMetropiaEnemyCharacterBase;

/**
 * @brief 몬스터 정보 DataTable의 행
 * @details 행 이름은 BP 에셋 이름을 사용한다. 시작 시 MonsterClass의 CDO에 MonsterTag를 덮어쓴다.
 */
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaMonsterInfoTableRow : public FTableRowBase
{
	GENERATED_BODY()

	// 태그를 적용할 몬스터 BP 클래스. 자식 BP는 부모 CDO 변경을 따라가지 않으므로 행을 따로 둔다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSoftClassPtr<AMetropiaEnemyCharacterBase> MonsterClass;

	// 퀘스트 처치 집계 등에 쓰는 몬스터 식별 태그
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(Categories="Monster"))
	FGameplayTag MonsterTag;
};
