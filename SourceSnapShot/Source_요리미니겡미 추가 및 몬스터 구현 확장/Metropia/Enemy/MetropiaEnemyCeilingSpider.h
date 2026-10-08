#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "MetropiaEnemyCeilingSpider.generated.h"

/**
 * @brief 천장거미(CEILING_STALKER) 몬스터가 사용하는 캐릭터 클래스
 * @details 천장 등반/낙하 공격 흐름은 UMetropiaBTTask_ClimbToCeiling, UMetropiaBTService_ShadowTelegraph,
 *			UMetropiaBTTask_DropAttack이 담당하므로 이 클래스는 빈 서브클래스로 둔다.
 */
UCLASS()
class METROPIA_API AMetropiaEnemyCeilingSpider : public AMetropiaEnemyCharacterBase
{
	GENERATED_BODY()

};
