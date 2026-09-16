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
	void OnActorTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnActorTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> rootScene;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> FrontCharacterTriggerVolume;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> BackCharacterTriggerVolume;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> CheckInsideTriggerVolume; //
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TArray<TObjectPtr<AActor>> OverlappingActors; // 현재 이동 플랫폼 안에 있는 엑터들 -> 이동 갱신하기 위함
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPrimitiveComponent> BaseMeshToAttach; // 이동 시 SetBase할 메쉬
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> WalkableCollider; 
};
