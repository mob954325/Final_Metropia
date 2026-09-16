#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaStationUIChangeActor.generated.h"

class UBoxComponent;

/**
 * @brief 지하철 역명 UI를 변경한다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaStationUIChangeActor : public AActor
{
	GENERATED_BODY()
	
public:
	AMetropiaStationUIChangeActor();
	
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	
protected:
	virtual void BeginPlay() override;

public:	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UBoxComponent> TriggerBox;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	FText TargetText;
};
