// 1. CallButton
// 2. Station::RequestTrain()
// 3. Train::Arrive()
// 4. Timeline Play
// 5. Spline 따라 Train Actor 이동
// 6. 도착
// 7. 문 열기

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaTrainCallButtonActor.generated.h"

class AMetropiaTrainArea;
/**
 * @brief TrainArea 엑터를 부르는 함수로 일정 시간 후 TrainArea가 온다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaTrainCallButtonActor : public AActor, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()
	
public:	
	AMetropiaTrainCallButtonActor();	
	
	UFUNCTION()
	bool TryWorldInteract_Implementation(AActor* Interactor) override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	TObjectPtr<AMetropiaTrainArea> TargetTrain;
};