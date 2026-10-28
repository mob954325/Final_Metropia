#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "MetropiaVisibilityGatedComponent.generated.h"

class UMetropiaVisionVignetteComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVisibilityGatedChanged, bool, bIsVisible);

/**
 * @brief 플레이어 시야(거리+LOS)에 따라 소유 액터의 메쉬/체력바를 자동으로 숨기고 보이는 범용 컴포넌트.
 * @details AI 로직은 이 컴포넌트와 무관하게 계속 동작한다. 시야 판정은 렌더링에만 영향을 준다.
 *			아무 액터에나 붙일 수 있다. 확장 로직이 필요하면 OnVisibilityChanged를 바인딩한다.
 *			
 *			[260921]
 *			IgnoreVisibilityGating 컴포넌트 태그를 가지고 있으면 무시할 수 있다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaVisibilityGatedComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaVisibilityGatedComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vision", meta=(ClampMin="0"))
	float VisionRadius = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vision", meta=(ClampMin="0"))
	float EyeHeightOffset = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vision", meta=(ClampMin="0"))
	float TargetHeightOffset = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vision")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	// 이 컴포넌트가 소유 액터의 UMetropiaEnemyWidgetComponent에 대해 ShowWidget()/HiddenWidget()을
	// 호출해도 되는지 여부. 사후(死後)처럼 외부에서 false로 설정하면, 메쉬 가시성은 평소처럼
	// LOS/거리 기준으로 계속 게이팅되지만 위젯(체력바) 표시는 더 이상 이 컴포넌트가 갱신하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vision")
	bool bManageWidgetVisibility = true;

	/**
	 * 시야 판정을 몇 초마다 할지. ( 260917 : KAN-713 )
	 *
	 * 예전에는 매 프레임이었다. 적 한 마리당 라인 트레이스가 초당 60번씩 나가는데,
	 * 사람이 걸어 들어와 보이기 시작하는 판정에 그만한 해상도는 필요 없다.
	 * 0 이하로 두면 예전처럼 매 프레임 한다.
	 *
	 * 값을 키울수록 싸지지만, 모퉁이를 돌 때 적이 나타나는 반응이 그만큼 늦어진다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vision", meta=(ClampMin="0.0"))
	float VisibilityCheckInterval = 0.1f;

	UPROPERTY(BlueprintAssignable, Category="Vision")
	FOnVisibilityGatedChanged OnVisibilityChanged;

	// 순수 판정 로직. 월드/트레이스 없이 자동화 테스트에서 직접 검증하기 위해 static으로 분리했다.
	static bool ShouldBeVisible(float DistanceSquared, float VisionRadiusSquared, bool bTraceBlocked, bool bWithinFieldOfView);
	
	UFUNCTION(BlueprintPure, Category="Vision")
	bool IsCurrentlyVisible() const;

	// 풀에서 쉬는 동안은 판정(라인 트레이스)을 멈추고, 다시 꺼낼 때는 숨김 상태에서 다시 시작한다. ( 261022 )
	void SetGatingActive(bool bActive);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	bool ComputeVisibility() const;
	void ApplyVisibility(bool bVisible);

	bool bIsVisible = false;

	mutable TWeakObjectPtr<APawn> CachedViewerPawn;

	// 뷰어의 비네트 컴포넌트. 매 프레임 FindComponentByClass로 찾으면 적 수만큼 플레이어의
	// 컴포넌트 목록을 선형 탐색하게 된다. 뷰어가 바뀔 때만 다시 찾는다. ( 260917 : KAN-713 )
	mutable TWeakObjectPtr<const UMetropiaVisionVignetteComponent> CachedVignetteComponent;
};
