#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MeropiaCookingFridgeActor.generated.h"

/**
 * @brief 요리 레벨의 냉장고. F키로 상호작용하면 플레이어 인벤토리 UI를 연다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMeropiaCookingFridgeActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	AMeropiaCookingFridgeActor();

protected:
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
};
