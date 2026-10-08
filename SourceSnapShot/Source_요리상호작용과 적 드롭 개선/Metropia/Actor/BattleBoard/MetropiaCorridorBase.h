#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/MetropiaBattleDatas.h"

class ACharacter;
class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
class UStaticMeshComponent;
struct FHitResult;

#include "MetropiaCorridorBase.generated.h"

/**
 * @brief 역 사이 복도 베이스 엑터
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaCorridorBase : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaCorridorBase();

	UFUNCTION(BlueprintPure, Category = "Corridor")
	bool HasOverlappingCharacter() const;

	UFUNCTION(BlueprintPure, Category = "Corridor")
	int32 GetOverlappingCharacterCount() const;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Corridor|Camera")
	FMetropiaCameraProfile CorridorCameraProfile;

protected:
	virtual void BeginPlay() override;

public:	
	virtual void Tick(float DeltaTime) override;

private:
	UFUNCTION()
	void OnCharacterTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnCharacterTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> rootScene;

	// UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	// TObjectPtr<UStaticMeshComponent> corridorMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> characterTriggerVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TArray<TObjectPtr<ACharacter>> overlappingCharacters;
};
