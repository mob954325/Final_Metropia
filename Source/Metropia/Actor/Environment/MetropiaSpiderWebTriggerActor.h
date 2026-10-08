#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaSpiderWebTriggerActor.generated.h"

class AMetropiaEnemyCeilingSpider;
class AMetropiaCharacter;
class UStaticMeshComponent;
class USphereComponent;
class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSpiderWebPlayerOverlap, AMetropiaCharacter*, Player);

/**
 * @brief EnemyCeilingSpider가 깨어나는 기능이 있는 트리거 액터
 * @author 이성호
 * @details 레벨에 배치된 거미에 참조하면 해당 엑터에 오버랩 될 때 BT가 실행한다.
 */
UCLASS()
class METROPIA_API AMetropiaSpiderWebTriggerActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaSpiderWebTriggerActor();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spider Web|Events")
	TArray<TObjectPtr<AMetropiaEnemyCeilingSpider>> TargetSpiders;
	
	UPROPERTY(BlueprintAssignable, Category="Spider Web|Events")
	FSpiderWebPlayerOverlap OnPlayerOverlap;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spider Web|Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<USphereComponent> TriggerSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spider Web|Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> WebMesh;
};