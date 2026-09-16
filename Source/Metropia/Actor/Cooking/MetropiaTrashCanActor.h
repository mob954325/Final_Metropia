#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"
#include "Metropia/Interface/MetropiaInteractableInterface.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaTrashCanActor.generated.h"

class USphereComponent;
/**
 * @brief 장사 레벨에 사용할 쓰레기통 엑터로 아이템을 감지하면 해당 아이템 엑터를 제거한다.
 * @author 이성호
 * 
 */
UCLASS()
class METROPIA_API AMetropiaTrashCanActor : public AActor, public IMeropiaCookingItemReceiverInterface, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()
	
public:	
	AMetropiaTrashCanActor();

protected:
	virtual void BeginPlay() override;

public:	
	virtual bool TryReceiveItem_Implementation(AActor* ItemActor) override;	
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrashCan", meta=(AllowPrivateAccess=true))
	TObjectPtr<USceneComponent> RootSceneComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrashCan", meta=(AllowPrivateAccess=true))
	TObjectPtr<UMeshComponent> MeshComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category= "TrashCan|Trigger", meta=(AllowPrivateAccess=true))
	TObjectPtr<USphereComponent> TriggerSphere; 
};
