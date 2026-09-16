/*
* [260730] UMetropiaEnemyInteractionIconComponent에서 적 의존부(사망 판정)를 제외한
*          아이콘 생성/표시 로직만 분리해 범용 베이스 클래스로 신규 작성.
* @date 2026-07-30
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaInteractionIconComponent.generated.h"

class UMetropiaInteractionIcon;
class USphereComponent;
class UWidgetComponent;

/**
 * @brief 상호작용 아이콘용 트리거 스피어와 위젯컴포넌트를 만들고 표시/활성을 제어하는 컴포넌트
 * @authors 강성근
 * @details
 *		- 어떤 액터에도 붙을 수 있다. 언제 상호작용 가능해지는지는 이 컴포넌트가 알지 않는다.
 *		- 스피어 2개와 Screen Space 위젯컴포넌트를 OnRegister에서 직접 생성한다.
 *		    ViewSphere     : 아이콘을 보여줄 범위. ViewRadius로 크기를 정한다 (순수 연출값)
 *		    InteractSphere : 실제 F키가 먹는 범위. 크기를 이 컴포넌트가 갖지 않는다 (아래 참고)
 *		- Tick도 타이머도 쓰지 않는다. 상태 3개의 조합으로만 결정한다.
 *		    bLocalPlayerInView          : ViewSphere 오버랩이 갱신
 *		    bInteractionAvailable       : 소유 액터가 갱신 (SetInteractionAvailable)
 *		    bLocalPlayerInInteractRadius: InteractSphere 오버랩이 갱신
 *		  표시 = bLocalPlayerInView && bInteractionAvailable
 *		  활성 = 표시 && bLocalPlayerInInteractRadius
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaInteractionIconComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaInteractionIconComponent();

	virtual void OnRegister() override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	// 상호작용 가능여부 설정
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetInteractionAvailable(bool bInAvailable);

	// 루팅여부 설정. 아이콘이 체크표시로 변함
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetLooted(bool bInLooted);

	// 표시 조건 판정
	static bool ShouldShowIcon(bool bInLocalPlayerInView, bool bInInteractionAvailable);

	// 활성 조건 판정
	static bool ShouldActivateIcon(bool bInShouldShow, bool bInLocalPlayerInInteractRadius);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnSphereBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void OnSphereEndOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);
	
private:
	void CreateSpheres();
	void CreateIconWidget();

	// 스피어 하나를 만들어 부착까지 끝낸다. 두 스피어의 설정이 콜리전 프리셋까지 동일해서 공용화한다.
	USphereComponent* CreateSphere(FName ComponentName, float InitialRadius);

	// 소유 액터에서 아이콘과 스피어를 붙일 컴포넌트를 고른다. 캐릭터면 메시, 아니면 루트.
	USceneComponent* ResolveAttachTarget() const;

	// 두 콜백이 공유하는 실제 처리부. 어느 스피어에서 온 이벤트인지로 갱신할 상태를 고른다.
	void HandleSphereOverlap(const UPrimitiveComponent* Sphere, const AActor* OtherActor, bool bEntered);
	
	// InteractSphere 크기를 그 플레이어의 실제 F키 도달 범위로 맞춘다.
	void ResizeInteractSphereFor(const AActor* PlayerActor);
	
	// 아이콘 위젯을 얻는다. 없으면 다시 만들기를 시도한다.
	UMetropiaInteractionIcon* ResolveIconWidget();

	// 상태 변화 결과를 위젯 Visibility와 Activate에 반영한다. 두 애니메이션의 단일 진입점이다.
	void RefreshIcon();
	
	// 오버랩한 액터가 이 화면의 로컬 플레이어인지 판단한다.
	static bool IsLocalPlayerPawn(const AActor* OtherActor);
	
	// 아이콘이 보이기 시작하는 범위. 순수 연출값이라 이 컴포넌트가 소유한다. 
	UPROPERTY(EditAnywhere, Category="Interaction|Trigger", meta=(ClampMin="0.0"))
	float ViewRadius = 400.f;

	// 액터 BP에서 WBP_InteractionIcon을 지정한다. 비어 있으면 아이콘이 뜨지 않는다.
	UPROPERTY(EditDefaultsOnly, Category="Interaction|Icon")
	TSubclassOf<UMetropiaInteractionIcon> IconWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<USphereComponent> ViewSphere;

	// 크기는 ResizeInteractSphereFor가 정한다. 플레이어를 만나기 전까지는 0이라 아무것도 겹치지 않는다.
	UPROPERTY(Transient)
	TObjectPtr<USphereComponent> InteractSphere;

	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> IconWidgetComponent;

	// 위젯컴포넌트가 만든 아이콘 위젯 캐시. 표시/숨김은 이 위젯의 SetVisibility로만 제어한다.
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaInteractionIcon> IconWidget;

	bool bLocalPlayerInView = false;
	bool bLocalPlayerInInteractRadius = false;
	bool bInteractionAvailable = false;
	bool bLooted = false;
};
