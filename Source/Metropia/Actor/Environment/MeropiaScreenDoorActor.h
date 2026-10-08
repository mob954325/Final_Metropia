/// 메모
/// 1. Timeline으로 지하철 열기 닫기를 실행한다.
/// 2. 만약 스켈레탈 메쉬면 ABP를 사용해보는걸 고려해본다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MeropiaScreenDoorActor.generated.h"

UENUM()
enum EScreenDoorState
{
	Opening,
	Opened,
	Closing,
	Closed
};

/**
 * @brief 스크린토어 엑터 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMeropiaScreenDoorActor : public AActor/*, public IMetropiaWorldInteractableInterface*/
{
	GENERATED_BODY()
	
public:	
	AMeropiaScreenDoorActor();

protected:
	virtual void BeginPlay() override;

public:	
	virtual void Tick(float DeltaTime) override;
	
	// virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;

	void UpdateHighlightFade();
	
	UFUNCTION(BlueprintCallable, Category = "Highlight")
	void StartHighlightFade(UMaterialInstanceDynamic* TargetMID,bool bFadeIn);
	
protected:	
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CurrentHighlightMID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Highlight")
	TObjectPtr<UCurveFloat> HighlightCurve;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Highlight")
	FName HighlightParameterName = TEXT("AlphaAmount");

	FTimerHandle HighlightTimerHandle;

	float HighlightStartTime = 0.0f;
	bool bHighlightFadeIn = true;
};
