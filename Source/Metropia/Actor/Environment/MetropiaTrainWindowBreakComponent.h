/**
 * [261026] 열차 창문 파괴 관리 컴포넌트 추가
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "MetropiaTrainWindowBreakComponent.generated.h"

class AMetropiaTrainWindow;
class UMaterialInterface;
class UMeshComponent;

/**
 * @brief 열차(소유 액터)에 붙어서 창문 액터들을 관리한다.
 * @details
 *  1. 평소: 열차 메시의 유리가 그대로 보이고, 창문 액터의 온전한 판은 숨겨져 있다.
 *  2. BreakWindows: 같은 프레임에 열차 유리 머티리얼을 투명으로 바꾸고, 창문 액터의 온전한 판을 보이게 한다.
 *  3. 창문 액터를 BreakStagger 간격으로 몬스터 위치에서 가까운 순서대로 깨뜨린다.
 *  4. 파편은 창문 액터의 PieceLifetime 뒤에 사라진다. ClearPieces로 즉시 지울 수도 있다.
 *
 *  창문 액터는 소유 액터의 자식 액터(ChildActorComponent)이거나 AttachToActor로 붙어 있으면 자동으로 수집된다.
 *  한 번 깬 유리는 복원하지 않는다. (열차 재사용은 고려하지 않음)
 */
UCLASS(ClassGroup = (TrainWindow), meta = (BlueprintSpawnableComponent))
class METROPIA_API UMetropiaTrainWindowBreakComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaTrainWindowBreakComponent();

	/**
	 * 모든 창문을 깨뜨린다. 이미 시작했다면 아무 일도 하지 않는다.
	 * @param SpawnLocation 몬스터가 나타나는 위치. 이 위치에서 가까운 창문부터 깨진다.
	 * @param MaxWindows 깨뜨릴 최대 창문 수. 0이면 전부.
	 */
	UFUNCTION(BlueprintCallable, Category = "TrainWindow")
	void BreakWindows(const FVector& SpawnLocation, int32 MaxWindows = 0);

	/**
	 * 열차 유리를 투명으로 만들고 창문 액터의 온전한 판을 같은 프레임에 보이게 한다.
	 * 몬스터 진입 연출에서는 열차가 도착하는 순간 이것만 호출하고, 유리는 몬스터가 부딪힌 순간에 깨뜨린다.
	 * 여러 번 불러도 한 번만 동작한다.
	 */
	UFUNCTION(BlueprintCallable, Category = "TrainWindow")
	void PrepareGlass();

	/** 지정한 충돌 지점과 방향(월드, 바깥 -> 안쪽)으로 창문 하나를 깨뜨린다. 몬스터가 부딪힌 위치를 그대로 쓸 때 사용한다. */
	void BreakWindowAt(AMetropiaTrainWindow* Window, const FVector& WorldImpactPoint, const FVector& WorldImpactDir, float Strength);

	const TArray<TWeakObjectPtr<AMetropiaTrainWindow>>& GetWindows() const { return Windows; }

	/** 남아 있는 파편을 즉시 지운다. 열차가 이동을 시작할 때 호출한다. */
	UFUNCTION(BlueprintCallable, Category = "TrainWindow")
	void ClearPieces();

	/** 창문 액터를 다시 수집하고 온전한 판을 숨긴다. 창문 액터를 런타임에 새로 붙였을 때만 호출한다. */
	UFUNCTION(BlueprintCallable, Category = "TrainWindow")
	void RefreshWindows();

	UFUNCTION(BlueprintPure, Category = "TrainWindow")
	bool HasBrokenWindows() const { return bBreakStarted; }

	/** 열차 메시에서 투명으로 바꿀 유리 머티리얼 (머티리얼 인스턴스의 부모를 따라가며 비교한다) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow")
	TArray<TSoftObjectPtr<UMaterialInterface>> GlassMaterialsToHide;

	/** 유리 슬롯에 대신 끼울 완전 투명 머티리얼 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow")
	TSoftObjectPtr<UMaterialInterface> HiddenMaterial;

	/** 창문 사이의 파괴 간격 (초). 0이면 한 프레임에 모두 깬다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow", meta = (ClampMin = "0.0", Units = "s"))
	float BreakStagger = 0.08f;

	/** 0보다 크면 파괴 시 창문의 TargetPieceCount를 이 값으로 덮어쓴다. 8개를 함께 깰 때는 30 이하를 권장한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow", meta = (ClampMin = "0"))
	int32 PieceCountOverride = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow")
	float ImpactStrength = 1.0f;

	/** 충돌 지점을 창 중심에서 흩뜨리는 범위 (cm, 창 로컬 Y/Z 반폭) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow")
	FVector2D ImpactScatter = FVector2D(30.0, 20.0);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void CollectWindows();
	void HideTrainGlass();
	bool IsHiddenTarget(const UMaterialInterface* Material, const TArray<const UMaterialInterface*>& Targets) const;
	void BreakWindow(AMetropiaTrainWindow* Window);
	void BreakNextPending();

	TArray<TWeakObjectPtr<AMetropiaTrainWindow>> Windows;

	TArray<TWeakObjectPtr<AMetropiaTrainWindow>> PendingBreaks;
	int32 NextPendingIndex = 0;
	FTimerHandle StaggerTimer;

	bool bGlassPrepared = false;
	bool bBreakStarted = false;
};
