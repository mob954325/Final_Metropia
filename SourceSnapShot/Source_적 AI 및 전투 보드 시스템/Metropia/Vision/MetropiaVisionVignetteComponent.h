#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaVisionVignetteComponent.generated.h"

class UMaterialParameterCollection;

/**
 * @brief 플레이어 위치를 MPC_Vision에 매 틱 반영해 화면 비네트 포스트 프로세스가 따라오게 하는 초경량 컴포넌트.
 * @details 실제 벽 차폐 계산은 하지 않는다. 순수 거리 기반 연출용.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaVisionVignetteComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaVisionVignetteComponent();

	// 에디터에서 만든 MPC_Vision 에셋을 여기에 할당한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	TObjectPtr<UMaterialParameterCollection> VisionMPC;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	FName PlayerLocationParamName = "PlayerLocation";

	// MPC_Vision에서 플레이어가 바라보는 방향(GetActorForwardVector())을 받을 Vector 파라미터 이름.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vision")
	FName PlayerForwardParamName = "PlayerForward";

	// VisionMPC가 유효한지만 판단하는 순수 함수. 월드 없이 자동화 테스트에서 검증하기 위해 분리했다.
	static bool ShouldUpdateVisionMPC(const UMaterialParameterCollection* InVisionMPC);

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
};
