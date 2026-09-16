#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaResultMapCapture.generated.h"

/**
 * @brief 결과창에 사용할 맵을 캡쳐하는 엑터 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaResultMapCapture : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaResultMapCapture();

protected:
	virtual void BeginPlay() override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneCaptureComponent2D> SceneCapture;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly)
	TObjectPtr<AActor> MapActor;	
	
public:	
};
