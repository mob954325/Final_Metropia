/*
* [260929] 레벨에 전역 PP 연결이 없을 때 로컬 카메라에 흑백 재질 연결
* [260929] 사망 연출용 MPC_Grayscale.Intensity 제어 컴포넌트 추가
* @date 2026-09-29
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaDeathGrayscaleComponent.generated.h"

class UMaterialParameterCollection;
class UMaterialInterface;

/** 사망 연출의 화면 흑백 강도를 MPC에 전달한다. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaDeathGrayscaleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaDeathGrayscaleComponent();

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="DeathGrayscale")
	TObjectPtr<UMaterialParameterCollection> GrayscaleMPC;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="DeathGrayscale")
	TObjectPtr<UMaterialInterface> GrayscalePostProcess;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="DeathGrayscale")
	FName IntensityParamName = "Intensity";

	float GetIntensity() const;
	void SetIntensity(float InIntensity);

private:
	void EnsurePostProcessMaterial();
	bool bPostProcessMaterialChecked = false;
};
