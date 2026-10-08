/*
* [261006] 알림 UI에서 기존 상호작용 위치를 참조할 수 있도록 오프셋 조회 추가
* @date 2026-10-06
* [261002] 월드 상호작용 대상에 주입할 행동 위젯 컨트롤러 추가
* [261002] PC에서 위젯 하나를 재사용하고 액터 데이터 컴포넌트를 구독하도록 변경
* [261002] 숨김 상태인 PC 대신 표시 전용 액터에 화면 위젯 컴포넌트를 생성
* @date 2026-10-02
* [261005] 물체 로컬 위치와 별도로 적용할 화면 공간 오프셋 설정 추가
* @date 2026-10-05
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaInteractionWidgetController.generated.h"

class APlayerController;
class UMetropiaInteractionActionBar;
class UMetropiaInteractionDataComponent;
class USceneComponent;
class UWidgetComponent;

/**
 * @brief 대상 액터의 이름과 행동 위젯을 생성하고 로컬 플레이어의 포커스에 맞춰 표시한다.
 * @details [261002] 표시 컨트롤러는 PC에 두고 선택된 대상의 데이터와 위치를 사용한다.
 */
UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaInteractionWidgetController : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaInteractionWidgetController();

	// 기존 컴포넌트를 재사용하며 InitializeInteraction에 한 번만 주입한다.
	// [261002] 이전 대상별 주입을 PC 소유 컨트롤러 재사용으로 변경한다.
	UFUNCTION(BlueprintCallable, Category="Interaction")
	static UMetropiaInteractionWidgetController* FindOrCreateForPlayer(APlayerController* PlayerController);

	// Interactor를 소유한 로컬 플레이어에게만 표시한다.
	// [261002] 인자는 표시 대상 액터이며 로컬 플레이어는 소유 PC에서 얻는다.
	UFUNCTION(BlueprintCallable, Category="Interaction")
	bool ShowInteraction(AActor* TargetActor);

	UFUNCTION(BlueprintCallable, Category="Interaction")
	void HideInteraction();

	// 화면 좌표에서 X 양수는 오른쪽, Y 양수는 아래쪽이며 UMG의 DPI 배율을 적용받는다.
	UFUNCTION(BlueprintCallable, Category="Interaction|Widget")
	void SetWidgetScreenOffset(const FVector2D& InOffset);

	UFUNCTION(BlueprintPure, Category="Interaction")
	UMetropiaInteractionActionBar* GetInteractionWidget() const { return InteractionWidget; }

	FVector GetWidgetRelativeLocation() const { return WidgetRelativeLocation; }
	FVector2D GetWidgetScreenOffset() const { return WidgetScreenOffset; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction|Widget")
	TSoftClassPtr<UMetropiaInteractionActionBar> InteractionWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction|Widget")
	FVector WidgetRelativeLocation = FVector(0.f, 0.f, 80.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction|Widget",
		meta=(ToolTip="물체 위치를 화면에 투영한 뒤 더하는 UMG 좌표 오프셋. X 양수는 오른쪽, Y 양수는 아래쪽."))
	FVector2D WidgetScreenOffset = FVector2D::ZeroVector;

private:
	UFUNCTION()
	void RefreshInteractionData();

	UFUNCTION()
	void HandleTargetDestroyed(AActor* DestroyedActor);

	bool CreateInteractionWidget(APlayerController* PlayerController, USceneComponent* AttachTarget);
	void ReleaseInteractionWidget();

	// PC의 기본 숨김 상태가 화면 위젯 표시에 영향을 주지 않도록 소유 액터를 분리한다.
	UPROPERTY(Transient)
	TObjectPtr<AActor> InteractionWidgetAnchor;

	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> InteractionWidgetComponent;

	UPROPERTY(Transient)
	TObjectPtr<UMetropiaInteractionActionBar> InteractionWidget;

	TWeakObjectPtr<AActor> InteractionTarget;
	TWeakObjectPtr<UMetropiaInteractionDataComponent> InteractionData;
};
