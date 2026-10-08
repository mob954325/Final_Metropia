#pragma once

#include "CoreMinimal.h"
#include "MetropiaCookingOrderType.h"
#include "GameFramework/Actor.h"
#include "MetropiaCookingCustomerSpawner.generated.h"

class ATargetPoint;
class AMeropiaCookingCustomerTableActor;
class AMetropiaCookingCustomerCharacter;
/**
 * @brief 손님 스폰너 엑터 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaCookingCustomerSpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaCookingCustomerSpawner();

protected:
	virtual void BeginPlay() override;

public:	
	UFUNCTION(BlueprintCallable)
	void StartSpawning();
	
	UFUNCTION(BlueprintCallable)
	void StopSpawning();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TArray<FMetropiaCookingOrderDef> CookingOrders;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Spawner")
	TSubclassOf<AMetropiaCookingCustomerCharacter> CustomerClass;	
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TObjectPtr<ATargetPoint> SpawnSceneComponent; // 월드에서 지정한다.
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	TArray<TObjectPtr<AMeropiaCookingCustomerTableActor>> TableActors; // 맵에 배치된 테이블 액터들 -> 월드에서 지정한다.
	
private:
	bool bSpawningActive = false;

	FTimerHandle SpawnDelayTimerHandle;
	
	void SpawnNextCustomer();
	void ScheduleNextSpawn();

	AMeropiaCookingCustomerTableActor* FindEmptyTable() const;
	bool TryGetRandomOrder(FMetropiaCookingOrderDef& OutOrder) const;
	
	UFUNCTION()
	void OnCustomerDestroyed();
};
