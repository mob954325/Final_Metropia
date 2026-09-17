#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaTrainTrailActor.generated.h"

class USplineComponent;
/**
 * @brief 열차가 이동할 경로 ( 반드시 4개 지점 설정할 것)
 * @author 이성호
 * @details 
 * 1 ------------- 2 -------------- 3------------- 4
 * 시작	          버튼             적 스폰          도착
 */
UCLASS()
class METROPIA_API AMetropiaTrainTrailActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaTrainTrailActor();

protected:
	virtual void BeginPlay() override;

public:	
	// 스플라인의 월드 위치 반환함
	FVector GetSplinePointLocationByIndex(int32 Index) const;
	
	// 스플라인 개수 반환
	int GetSplinePointsCount() const;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainLine")
	TObjectPtr<USceneComponent> RootSceneComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainLine")
	TObjectPtr<USplineComponent> TrainFollowLine;
};
