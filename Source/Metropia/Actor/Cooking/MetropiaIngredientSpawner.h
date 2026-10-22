/*
* [261006] 보유 재고 개수 복제 및 아이콘 위젯 개수 표시 추가
* [261020] 영업 라운드 중에만 상호작용 가능하도록 제한(IsInteractionAllowed, 영업 시작/종료 시 포커스 표시 갱신)
*/
#pragma once

#include "CoreMinimal.h"
#include "MetropiaItemSpawner.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "MetropiaIngredientSpawner.generated.h"

class AMetropiaCookingCustomerSpawner;

/**
 * @brief 장사 레벨에서 사용하는 재료 스포너 입니다.
 * @author 이성호
 * @details 레벨에 진입할 때 스폰할 재료를 표시하고, 상호작용 시 재고를 소진하여 사용합니다.
 */
UCLASS()
class METROPIA_API AMetropiaIngredientSpawner : public AMetropiaItemSpawner
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
	virtual void SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Spawner")
	EMeropiaCookingIngredientType IngredientType = EMeropiaCookingIngredientType::None;

	// 원래 메시 위에 얇게 덮어 재고 소진 상태를 표시한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Spawner")
	TObjectPtr<UMaterialInterface> OutOfStockOverlayMaterial;

private:
	UFUNCTION()
	void HandleStockChanged(EMeropiaCookingIngredientType ChangedType, int32 NewCount);

	UFUNCTION()
	void OnRep_OutOfStock();

	UFUNCTION()
	void OnRep_StockCount();

	// 영업 시작/종료 시점에 호출된다. 포커스 중이면 안내 위젯과 오버레이를 현재 상태에 맞게 갱신한다.
	UFUNCTION()
	void HandleCustomerSpawnStart(float Duration);

	UFUNCTION()
	void HandleCustomerSpawnEnd();

	// 영업 라운드 중이어야 재료를 집을 수 있다. 레벨에 손님 스포너가 없으면 제한하지 않는다.
	bool IsInteractionAllowed();
	void BindCustomerSpawner();
	void RefreshFocusState();

	void RefreshStockState();
	void ApplyStockVisualState();

	// 아이콘 위젯(UMetropiaCookingStockIconWidget)에 현재 StockCount를 반영한다.
	void RefreshStockCountWidget();

	UPROPERTY(ReplicatedUsing=OnRep_OutOfStock)
	bool bOutOfStock = true;

	// 서브시스템 재고는 머신별이라 클라이언트 표시용으로 서버 값을 복제한다.
	UPROPERTY(ReplicatedUsing=OnRep_StockCount)
	int32 StockCount = 0;

	bool bIsFocused = false;

	TWeakObjectPtr<AMetropiaCookingCustomerSpawner> CachedCustomerSpawner;

	// 사운드
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Cooking|Audio", meta=(AllowPrivateAccess=true))
	FName InteractSoundID = NAME_None;
};
