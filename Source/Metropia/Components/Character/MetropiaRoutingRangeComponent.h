/*
* [261002] 실제 F 입력 대상 선택과 아이콘 활성화 상태를 공유
* [261002] 선택된 대상에 행동 위젯 컨트롤러를 주입하고 표시 상태 관리
* @date 2026-10-02
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaRoutingRangeComponent.generated.h"

class UMetropiaInteractionIconComponent;
class UMetropiaInteractionWidgetController;
class UDecalComponent;
class UMaterialInterface;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaRoutingRangeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaRoutingRangeComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void OnRegister() override;
	virtual void OnUnregister() override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	// 아이콘 강조와 F 입력이 함께 사용하는 실제 월드 상호작용 대상.
	AActor* FindWorldInteractionTarget() const;

	UFUNCTION(BlueprintPure, Category="Routing Range")
	float GetRoutingRange() const { return RoutingRange; }

	UFUNCTION(BlueprintPure, Category="Routing Range|Visual")
	bool IsRangeDecalEnabled() const { return bShowRangeDecal; }

	UFUNCTION(BlueprintCallable, Category="Routing Range")
	void SetRoutingRange(float InRoutingRange);

	UFUNCTION(BlueprintPure, Category="Routing Range")
	bool IsActorInRoutingRange(const AActor* TargetActor) const;

	UFUNCTION(BlueprintPure, Category="Routing Range")
	bool IsLocationInRoutingRange(const FVector& TargetLocation) const;

	/**
	 * @brief 범위 데칼을 실제로 그려야 하는지 판단한다.
	 * @details 멤버 상태에 의존하지 않는 순수 함수라 단위 테스트가 가능하다.
	 *          RefreshRangeDecal()이 이 결과로 가시성과 생성 여부를 모두 결정한다.
	 */
	UFUNCTION(BlueprintPure, Category="Routing Range|Visual")
	static bool ShouldShowRangeDecal(bool bInShowRangeDecal, bool bHasMaterial, float InRoutingRange);

	UFUNCTION(BlueprintCallable, Category="Routing Range")
	void RefreshRangeDecal();

private:
	void SetFocusedInteractionIcon(UMetropiaInteractionIconComponent* NewIcon);
	void RefreshInteractionWidget(AActor* TargetActor);
	void ClearInteractionWidget();

	TWeakObjectPtr<UMetropiaInteractionIconComponent> FocusedInteractionIcon;
	TWeakObjectPtr<UMetropiaInteractionWidgetController> FocusedInteractionWidgetController;

	void CreateRangeDecal();
	FVector GetDecalRelativeLocation() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Routing Range", meta=(AllowPrivateAccess="true", ClampMin="0.0", UIMin="0.0"))
	float RoutingRange = 400.f;

	// KAN-338: 상호작용 범위를 보여주던 원형 데칼을 기획 결정에 따라 기본 비활성화한다.
	// 범위 판정 자체는 그대로 동작하며, 필요하면 이 값을 켜서 다시 볼 수 있다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Routing Range|Visual", meta=(AllowPrivateAccess="true"))
	bool bShowRangeDecal = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Routing Range|Visual", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMaterialInterface> RangeDecalMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Routing Range|Visual", meta=(AllowPrivateAccess="true", ClampMin="1.0", UIMin="1.0"))
	float DecalProjectionDepth = 128.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Routing Range|Visual", meta=(AllowPrivateAccess="true"))
	float DecalHeightOffset = 4.f;

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> RangeDecalComponent = nullptr;
};
