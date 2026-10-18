/*
* [261013] 이전·현재·다음 역명 입력과 위젯 컴포넌트 없는 ScreenRT 렌더링 추가
* @date 2026-10-13
*/

/// 메모
/// 1. Timeline으로 지하철 열기 닫기를 실행한다.
/// 2. 만약 스켈레탈 메쉬면 ABP를 사용해보는걸 고려해본다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MeropiaScreenDoorActor.generated.h"

class AMeropiaScreenDoorActor;
class FWidgetRenderer;
class UCurveFloat;
class UPrimitiveComponent;
class UTextureRenderTarget2D;
class UUserWidget;

// 승강장 접촉 트리거에 플레이어가 닿았을 때 (트리거가 활성화된 경우에만) 브로드캐스트된다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnScreenDoorPlayerTouched, AMeropiaScreenDoorActor*, ScreenDoor);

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Station")
	FText PrevName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Station")
	FText CurrName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Station")
	FText NextName;

	// 런타임에 역명을 바꾼 뒤 호출하면 ScreenRT를 다시 그린다.
	UFUNCTION(BlueprintCallable, Category = "Station")
	void RefreshStationName();

	// 플레이어가 승강장 접촉 트리거에 닿으면 호출된다. (열차 하차 완료 판정에 사용)
	UPROPERTY(BlueprintAssignable, Category = "ScreenDoor|Touch")
	FOnScreenDoorPlayerTouched OnPlayerTouched;

	// 승강장 접촉 트리거를 켜거나 끈다. 기본은 꺼져 있으며, 꺼져 있으면 플레이어가 닿아도 반응하지 않는다.
	UFUNCTION(BlueprintCallable, Category = "ScreenDoor|Touch")
	void SetPlayerTouchTriggerEnabled(bool bEnabled);

protected:
	// 접촉 트리거를 BP에서 직접 배치하려면 UPrimitiveComponent(박스 등)에 "PlayerTouchTrigger" 태그를 달면 그것을 쓴다.
	// 태그가 달린 컴포넌트가 없으면 아래 오프셋/크기로 루트에 박스를 런타임에 만든다. 문 애니메이션에 영향받지 않도록 루트 기준이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScreenDoor|Touch")
	FVector TouchTriggerOffset = FVector(0.0, 0.0, 100.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ScreenDoor|Touch")
	FVector TouchTriggerExtent = FVector(60.0, 60.0, 100.0);

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void BeginDestroy() override;

	UPROPERTY(EditDefaultsOnly, Category = "Station")
	TSubclassOf<UUserWidget> StationNameWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Station")
	FIntPoint StationRenderTargetSize = FIntPoint(1024, 1024);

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

private:
	// 접촉 트리거를 찾거나(태그) 만들어 충돌 설정과 오버랩 바인딩을 갖춘다. 이미 있으면 아무것도 하지 않는다.
	void EnsurePlayerTouchTrigger();

	UFUNCTION()
	void OnPlayerTouchTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(Transient)
	TObjectPtr<UPrimitiveComponent> PlayerTouchTrigger;

	bool bPlayerTouchTriggerEnabled = false;

	// ScreenRT 파라미터가 있는 머티리얼만 모으며 기존 BP의 MID는 재사용한다.
	void CollectStationMaterials();
	void DrawStationNameToRenderTarget();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> StationMaterials;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> StationNameWidget;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> StationRenderTarget;

	// 렌더 스레드의 작업이 끝난 뒤 해제하도록 BeginCleanup에 넘긴다.
	FWidgetRenderer* WidgetRenderer = nullptr;
};
