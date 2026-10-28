#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "MetropiaEnemyBee.generated.h"

/**
 * @brief 벌(BUZZ_DRIFTER) 몬스터가 사용하는 캐릭터 클래스
 * @details 지상 이동 대신 비행 이동 모드를 사용한다. 접근 궤적은 UMetropiaBTTask_SineApproach가 담당한다.
 */
UCLASS()
class METROPIA_API AMetropiaEnemyBee : public AMetropiaEnemyCharacterBase
{
	GENERATED_BODY()

public:
	AMetropiaEnemyBee();

protected:
	virtual void BeginPlay() override;

	// 풀에서 다시 나올 때 베이스가 걷기 모드로 되돌리므로 비행 모드를 다시 지정한다. ( 261022 )
	virtual void OnResetForReuse() override;
};
