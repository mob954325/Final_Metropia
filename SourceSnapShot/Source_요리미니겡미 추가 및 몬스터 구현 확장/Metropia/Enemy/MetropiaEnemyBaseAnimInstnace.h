#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "Animation/AnimInstance.h"
#include "MetropiaEnemyBaseAnimInstnace.generated.h"

/**
 * @brief 적이 사용할 애니메이션 인스턴스
 * @authors 이성호
 */
UCLASS()
class METROPIA_API UMetropiaEnemyBaseAnimInstnace : public UAnimInstance
{
	GENERATED_BODY()
	 
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	EEnemyState CurrentState = EEnemyState::Idle;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	float Speed = 0;
	
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
};
