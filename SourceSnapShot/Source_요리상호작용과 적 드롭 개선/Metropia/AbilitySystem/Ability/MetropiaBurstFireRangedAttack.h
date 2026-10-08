/**
 * @class : Montage Notify마다 발사하는 특수 원거리 공격 Ability
 */

#pragma once

#include "CoreMinimal.h"
#include "MetropiaRangedAttack.h"
#include "MetropiaBurstFireRangedAttack.generated.h"

UCLASS()
class METROPIA_API UMetropiaBurstFireRangedAttack : public UMetropiaRangedAttack
{
	GENERATED_BODY()

public:
	UMetropiaBurstFireRangedAttack();

protected:
	virtual bool ShouldFireOnlyOncePerActivation() const override;
};
