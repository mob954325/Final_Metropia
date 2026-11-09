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

	// 복도(열차) 위에 태울 캐릭터가 SetBase할 바닥 콜리전. ( 261029 : 자동 도착 몬스터를 열차에 태우기 위함 )
	UBoxComponent* GetWalkableCollider() const { return WalkableCollider; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Corridor|Camera")
	FMetropiaCameraProfile CorridorCameraProfile;

protected:
	virtual void BeginPlay() override;

	// Front / Back 진입 트리거. 자식 클래스가 접근할 수 있도록 protected로 둔다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor")
	TObjectPtr<UBoxComponent> FrontCharacterTriggerVolume;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor")
	TObjectPtr<UBoxComponent> BackCharacterTriggerVolume;

	// 복도(열차) 내부 점유 판정 볼륨. 자식 클래스가 점유 여부를 직접 판정할 수 있도록 protected로 둔다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor")
	TObjectPtr<UBoxComponent> CheckInsideTriggerVolume;

	// Front / Back 트리거 오버랩 이벤트. 자식 클래스에서 재정의해 사용한다. (부모는 아무 동작도 하지 않음)
	UFUNCTION()
	virtual void OnFrontCharacterTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	virtual void OnFrontCharacterTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	virtual void OnBackCharacterTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	virtual void OnBackCharacterTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

public:
	virtual void Tick(float DeltaTime) override;

private:
	// 자동화 테스트에서 Begin/End 오버랩 처리를 직접 검증한다.
	friend class FCorridorBaseAttachmentTest;

	UFUNCTION()
	void OnActorTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnActorTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> rootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TArray<TObjectPtr<AActor>> OverlappingActors; // 현재 이동 플랫폼 안에 있는 엑터들 -> 이동 갱신하기 위함
	
	// 캐릭터가 아니라서 이 복도에 AttachToActor로 붙인 액터들. 점유 볼륨을 벗어날 때 이 목록에 있는 것만 뗀다.
	// (BP_Train 아래 창문 같은 원래 자식 액터나 다른 곳이 붙인 액터는 건드리지 않기 위함)
	TSet<TWeakObjectPtr<AActor>> AttachedByCorridor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPrimitiveComponent> BaseMeshToAttach; // 이동 시 SetBase할 메쉬
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> WalkableCollider; 
};
