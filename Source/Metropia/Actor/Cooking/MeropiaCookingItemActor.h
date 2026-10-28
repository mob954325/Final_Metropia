#pragma once

#include "CoreMinimal.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MeropiaCookingItemActor.generated.h"

class UMeropiaCookingHeldItemComponent;
class UCapsuleComponent;
class UPrimitiveComponent;
class UStaticMeshComponent;

/**
 * @brief 요리 레벨에서 바닥에 놓인 낱개 아이템(재료/완성 요리 등). F키 상호작용으로
 *        캐릭터의 UMeropiaCookingHeldItemComponent에 손으로 집힌다.
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMeropiaCookingItemActor : public AMetropiaItemActor
{
	GENERATED_BODY()

public:
	AMeropiaCookingItemActor();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category="Cooking|Item")
	UStaticMeshComponent* GetItemMesh() const { return ItemMesh; }

	UFUNCTION(BlueprintCallable, Category="Cooking|Item")
	void SetPhysicsEnabled(bool bIsHidden, bool bIsPhysicsEnabled);

	UFUNCTION(BlueprintCallable, Category="Cooking|Item")
	bool Launch(const FVector& Direction, float Speed);

	UFUNCTION(BlueprintPure, Category="Cooking|Item")
	int32 GetSalePrice() const { return SalePrice; }

	void RefreshSalePrice();

	// 지연 스폰을 마치기 전에 자동 수신과 충돌을 차단한다.
	void PrepareForInventory();
	void SetHoldingComponent(UMeropiaCookingHeldItemComponent* Component);
	UMeropiaCookingHeldItemComponent* GetHoldingComponent() const;
	bool CanAutoReceive() const;

	// BP에서 설정한 아이템 고유 크기(스폰 직후 ItemMesh의 RelativeScale3D). ItemMesh가
	// 루트 컴포넌트라 액터 스케일과 같다. 픽업 시 SnapToTargetIncludingScale로, 배치 시
	// TryPutDown의 SetActorTransform으로 스케일이 덮어써지는 걸 되돌리기 위해 보관한다.
	UFUNCTION(BlueprintPure, Category="Cooking|Item")
	FVector GetOriginalItemScale() const { return OriginalItemScale; }

	// 스폰 transform의 스케일이 BeginPlay에서 원본 스케일로 저장되는 것을 되돌릴 때 쓴다.
	// 도마처럼 스폰 크기와 손에 들 때 크기가 다른 스포너가 서버에서 호출한다.
	void SetOriginalItemScale(const FVector& NewScale) { OriginalItemScale = NewScale; }

	UFUNCTION(BlueprintCallable, Category="Cooking|Item")
	void PlayPlacePopAnimation();
	
	// 음식 썰리는 애니메이션을 위한 블루프린트 구현 함수
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category="Cooking|Item")
	void PlaySliceAnimation(int index);

	// 연출 구간의 스케일 배율. StartScale에서 시작해 45% 지점에서 Overshoot을 찍고
	// 1로 수렴한다. Duration이 0 이하이거나 Elapsed가 Duration 이상이면 정확히 1이다.
	static float ComputePlacePopScale(float Elapsed, float Duration, float StartScale, float Overshoot);

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Item")
	TSubclassOf<AMeropiaCookingItemActor> ChoppedItemActorClass; // 손질된 아이템

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Item")
	TSubclassOf<AMeropiaCookingItemActor> CookedItemActorClass; // 요리된 아이템	

protected:
	virtual void BeginPlay() override;
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;

	UFUNCTION()
	void OnDetectReceiver(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Item")
	TObjectPtr<UStaticMeshComponent> ItemMesh;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Item", meta=(ClampMin="0.0"))
	float PlacePopDuration = 0.25f;

	// 0으로 두면 스케일 0에서 시작해 렌더링·물리가 퇴화하므로 하한을 둔다.
	UPROPERTY(EditDefaultsOnly, Category="Cooking|Item", meta=(ClampMin="0.01"))
	float PlacePopStartScale = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category="Cooking|Item", meta=(ClampMin="1.0"))
	float PlacePopOvershoot = 1.15f;

private:
	UFUNCTION()
	void OnRep_PhysicsEnabled();
	void ApplyPhysicsEnabled();

	UPROPERTY(ReplicatedUsing=OnRep_PhysicsEnabled)
	bool bPhysicsEnabled = true;

	bool bPreparingForInventory = false;
	TWeakObjectPtr<UMeropiaCookingHeldItemComponent> HoldingComponent;

	UPROPERTY(VisibleInstanceOnly, Category="Cooking|Item")
	int32 SalePrice = 0;

	// BeginPlay 시점(첫 상호작용보다 먼저)에 캡처해두는 원본 스케일. 이후 픽업/배치를
	// 아무리 반복해도 이 값으로 복원한다.
	FVector OriginalItemScale = FVector::OneVector;

	// 연출 시작 시 저장하는 원본 상대 스케일. ItemMesh가 루트 컴포넌트라 이 값은
	// 액터 스케일과 같다. 하드코딩된 1로 되돌리면 BP에서 크기를 조정한 아이템이 망가진다.
	FVector PlacePopOriginalScale = FVector::OneVector;

	float PlacePopElapsedSeconds = 0.f;

	bool bIsPlacePopPlaying = false;
};
