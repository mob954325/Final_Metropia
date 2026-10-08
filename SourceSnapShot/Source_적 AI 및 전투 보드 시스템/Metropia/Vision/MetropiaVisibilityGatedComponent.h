#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "MetropiaVisibilityGatedComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVisibilityGatedChanged, bool, bIsVisible);

/**
 * @brief 플레이어 시야(거리+LOS)에 따라 소유 액터의 메쉬/체력바를 자동으로 숨기고 보이는 범용 컴포넌트.
 * @details AI 로직은 이 컴포넌트와 무관하게 계속 동작한다. 시야 판정은 렌더링에만 영향을 준다.
 *			아무 액터에나 붙일 수 있다. 확장 로직이 필요하면 OnVisibilityChanged를 바인딩한다.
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

	// 시야각 반각(도). 총 시야각은 이 값의 2배. 뷰어가 바라보는 방향 기준 좌우로 이 각도 안에 있어야 보인다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vision", meta=(ClampMin="0", ClampMax="180"))
	float FieldOfViewHalfAngleDegrees = 60.f;

	// 이 컴포넌트가 소유 액터의 UMetropiaEnemyWidgetComponent에 대해 ShowWidget()/HiddenWidget()을
	// 호출해도 되는지 여부. 사후(死後)처럼 외부에서 false로 설정하면, 메쉬 가시성은 평소처럼
	// LOS/거리 기준으로 계속 게이팅되지만 위젯(체력바) 표시는 더 이상 이 컴포넌트가 갱신하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vision")
	bool bManageWidgetVisibility = true;

	UPROPERTY(BlueprintAssignable, Category="Vision")
	FOnVisibilityGatedChanged OnVisibilityChanged;

	// 순수 판정 로직. 월드/트레이스 없이 자동화 테스트에서 직접 검증하기 위해 static으로 분리했다.
	static bool ShouldBeVisible(float DistanceSquared, float VisionRadiusSquared, bool bTraceBlocked, bool bWithinFieldOfView);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	bool ComputeVisibility() const;
	void ApplyVisibility(bool bVisible);

	bool bIsVisible = false;

	mutable TWeakObjectPtr<APawn> CachedViewerPawn;
};
