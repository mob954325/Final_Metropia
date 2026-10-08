#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaDeadZoneCamera.generated.h"

class UCameraComponent;

UCLASS()
class METROPIA_API AMetropiaDeadZoneCamera : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaDeadZoneCamera();

protected:
	virtual void BeginPlay() override;

public:	
	virtual void Tick(float DeltaTime) override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DeadZoneX = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)	
	float DeadZoneY = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)	
	float FollowSpeed = 1.f;
	
	FVector2D DeadZoneSize = FVector2D(300.f, 200.f);
	float MaxFollowDistance = 500.f;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UCameraComponent> MainCamera;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<APawn> TargetPawn;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<USceneComponent> CameraPivot;

	FVector LookTargetLocation = FVector::ZeroVector;
};
