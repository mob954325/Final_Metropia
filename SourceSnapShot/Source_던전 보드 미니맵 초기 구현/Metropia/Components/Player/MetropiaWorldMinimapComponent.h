/**
 *@class 렌더타겟 저장용 컴포넌트입니다.
 *@brief 미니맵 위젯에서 알아서 불러갑니다.
 *@authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaWorldMinimapComponent.generated.h"


class USpringArmComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class METROPIA_API UMetropiaWorldMinimapComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UMetropiaWorldMinimapComponent();

public:	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	UTextureRenderTarget2D* RenderTarget2D;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USpringArmComponent* CaptureSpringArm;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneCaptureComponent2D* SceneCaptureComponent;

protected:
	virtual void OnRegister() override;

private:
	void AttachMinimapComponentsToOwner();
	void SetCaptureComponentFalgs();
};
