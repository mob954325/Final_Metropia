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
 *		  소유 액터가 SetInteractionAvailable로 알려준다. 기본값이 false이므로 알려주지 않으면 아이콘이 뜨지 않는다.
 *		- 스피어 2개와 Screen Space 위젯컴포넌트를 OnRegister에서 직접 생성한다.
 *		  (UMetropiaRoutingRangeComponent::CreateRangeDecal과 같은 방식)
 *		    ViewSphere     : 아이콘을 보여줄 범위. ViewRadius로 크기를 정한다 (순수 연출값)
 *		    InteractSphere : 실제 F키가 먹는 범위. 크기를 이 컴포넌트가 갖지 않는다 (아래 참고)
 *		- Tick도 타이머도 쓰지 않는다. 상태 3개의 조합으로만 결정한다.
 *		    bLocalPlayerInView          : ViewSphere 오버랩이 갱신
 *		    bInteractionAvailable       : 소유 액터가 갱신 (SetInteractionAvailable)
 *		    bLocalPlayerInInteractRadius: InteractSphere 오버랩이 갱신
 *		  표시 = bLocalPlayerInView && bInteractionAvailable
 *		  활성 = 표시 && bLocalPlayerInInteractRadius
 *		- 상태를 나눈 이유: 플레이어가 이미 스피어 안에 서 있는 상태에서 상호작용이 가능해지면 새 BeginOverlap이
 *		  발생하지 않는다. 오버랩만으로 판단하면 그 경우 아이콘이 영원히 안 뜬다.
 *		- 활성 조건이 표시 조건에 종속된 이유: Collapsed 상태에서는 Slate가 위젯을 tick하지 않아
 *		  Activate 재생이 진행되지 않는다. 그런데도 재생했다고 기록되면 다음 표시 때 상태가 어긋난다.
 *		- 스피어와 위젯컴포넌트는 캐릭터면 캡슐(루트)이 아니라 스켈레탈 메시에, 그 외 액터면 루트에 붙인다.
 *		  루트가 없는 액터에는 아무것도 생성되지 않는다.
 *		- 아이콘의 화면상 높이는 3D 오프셋으로 주지 않는다. 부모 회전이 상대 위치에 곱해져서 래그돌이 굴러
 *		  누우면 오프셋이 옆으로 밀린다. 높이는 WBP 루트 Canvas Panel 슬롯 Position으로 준다.
 *		- 아이콘 표시와 실제 F키 처리는 별개다. F키는 UMetropiaInteractionAbility가 ECC_ItemTrace 오버랩으로
 *		  IMetropiaWorldInteractableInterface 구현 액터를 찾아 처리한다.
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

	// 지금 상호작용이 가능한 대상인지 알려준다. 소유 액터가 그 시점에 호출한다.
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetInteractionAvailable(bool bInAvailable);

	// 한 번이라도 루팅됐는지 알려준다. 아이콘이 체크 표시로 바뀐다.
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetLooted(bool bInLooted);

	// 표시 조건 판정. 상태만 받는 순수 함수라 월드 없이 검증할 수 있다.
	static bool ShouldShowIcon(bool bInLocalPlayerInView, bool bInInteractionAvailable);

	// 활성 조건 판정. 표시되지 않는 동안에는 절대 활성되지 않아야 한다.
	static bool ShouldActivateIcon(bool bInShouldShow, bool bInLocalPlayerInInteractRadius);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/**
	 * @brief 소유 액터의 현재 상태를 읽어 bInteractionAvailable을 맞춘다. BeginPlay와 ViewSphere 진입 시점에 호출된다.
	 * @details 기본 구현은 아무것도 하지 않는다. 푸시(SetInteractionAvailable)만으로 충분한 액터를 위한 기본값이다.
	 *			푸시가 서버에서만 발생하는 등 클라이언트가 놓칠 수 있는 파생 클래스가 여기서 직접 읽어 간다.
	 */
	virtual void RefreshInteractionAvailableFromOwner() {}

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

	/**
	 * @brief InteractSphere 크기를 그 플레이어의 실제 F키 도달 범위로 맞춘다.
	 * @details 값을 이 컴포넌트가 들지 않는다. F키 판정은 UMetropiaInteractionAbility가
	 *			플레이어의 UMetropiaRoutingRangeComponent::RoutingRange로 하므로, 그 값을 그대로 읽어 쓴다.
	 *			반경을 복제해두면 어긋나지만, 이렇게 하면 RoutingRange가 단일 진실 공급원으로 남는다.
	 *
	 *			ViewRadius로 클램프한다. InteractSphere가 ViewSphere보다 커지면 ViewSphere를 통과하지 않고도
	 *			활성 범위에 들어가는 구간이 생겨 상태 순서가 깨진다.
	 */
	void ResizeInteractSphereFor(const AActor* PlayerActor);

	/**
	 * @brief 아이콘 위젯을 얻는다. 없으면 다시 만들기를 시도한다.
	 * @details OnRegister 시점에는 UWidgetComponent::InitWidget이 위젯을 못 만들 수 있다.
	 *			CreateWidget(World, ...)이 GameInstance나 PlayerController를 요구하는데 그때는 아직 없을 수 있다.
	 *			생성 시 한 번만 캐싱하면 그 경우 영구히 null로 남아 아이콘이 절대 뜨지 않는다.
	 */
	UMetropiaInteractionIcon* ResolveIconWidget();

	// 상태 변화 결과를 위젯 Visibility와 Activate에 반영한다. 두 애니메이션의 단일 진입점이다.
	void RefreshIcon();

	/**
	 * @brief 오버랩한 액터가 이 화면의 로컬 플레이어인지 판단한다.
	 * @details 멀티플레이에서 내 화면에는 다른 플레이어 폰도 존재한다. 이 검사가 없으면 파티원이
	 *			시체 옆을 지나갈 때마다 내 화면에 아이콘이 뜬다.
	 */
	static bool IsLocalPlayerPawn(const AActor* OtherActor);

	/**
	 * @brief 아이콘이 보이기 시작하는 범위. 순수 연출값이라 이 컴포넌트가 소유한다.
	 * @details 플레이어의 RoutingRange보다 커야 한다. 작거나 같으면 InteractSphere가 ViewSphere로
	 *			클램프되면서 두 범위가 같아지고, Activate가 표시와 동시에 항상 켜져 의미가 없어진다.
	 *			어긋나면 ResizeInteractSphereFor가 경고 로그를 남긴다.
	 */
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
