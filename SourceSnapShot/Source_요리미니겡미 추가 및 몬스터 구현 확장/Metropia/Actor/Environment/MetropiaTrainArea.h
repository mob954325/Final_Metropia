#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Metropia/Actor/BattleBoard/MetropiaCorridorBase.h"
#include "MetropiaTrainArea.generated.h"

enum class EMetropiaSoundCategory : uint8;
class AActor;
class USplineComponent;

UENUM(BlueprintType)
enum class ETrainAreaMeshToHide : uint8
{
	MeshA UMETA(DisplayName = "Mesh A"),
	MeshB UMETA(DisplayName = "Mesh B")
};

/**
 * @brief 진입 시 메쉬가 하나 꺼지게 할 수 있고 스플라인 컴포넌트를 통해 양쪽 라이트가 움직이는 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaTrainArea : public AMetropiaCorridorBase
{
	GENERATED_BODY()

public:
	AMetropiaTrainArea();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea")
	FName SoundID; 

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrainArea")
	EMetropiaSoundCategory SoundType;
	
private:
	void PlaySound();
	void StopSound();
	
	FName GetMeshTagToHide() const;
	void UpdateMeshVisibility(bool bShouldHide);
	void UpdateShowOnTriggerMeshVisibility(bool bShouldShow);
	void MoveLightAlongSpline(
		AActor* LightActor,
		USplineComponent* LightSpline,
		const FRuntimeFloatCurve& MoveSpeedCurve,
		float ElapsedTime,
		float& CurrentDistance,
		float DeltaTime);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Mesh", meta = (AllowPrivateAccess = "true"))
	ETrainAreaMeshToHide meshToHide = ETrainAreaMeshToHide::MeshA;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USplineComponent> lightSplineA;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USplineComponent> lightSplineB;

	// 레벨에 배치된 별도의 라이트 액터를 TrainArea 인스턴스에서 지정한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AActor> lightActorA;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AActor> lightActorB;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	FRuntimeFloatCurve lightMoveSpeedA;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TrainArea|Light", meta = (AllowPrivateAccess = "true"))
	FRuntimeFloatCurve lightMoveSpeedB;

	bool bWasOverlappingCharacter = false;
	float lightMoveElapsedTime = 0.0f;
	float currentLightDistanceA = 0.0f;
	float currentLightDistanceB = 0.0f;
};
