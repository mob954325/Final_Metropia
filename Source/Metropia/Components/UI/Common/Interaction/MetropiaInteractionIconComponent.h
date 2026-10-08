/*
* [261006] 초기화 시 이미 표시 범위 안에 있던 로컬 플레이어를 인식하도록 오버랩 동기화 추가
* [261006] DT에서 지정하는 아이콘 위젯 로컬 오프셋 설정 추가
* [261006] 로컬 오프셋을 기준점 오프셋(SetAnchorOffset)으로 변경하고 기준점 월드 위치 조회(GetAnchorWorldLocation) 추가
* @date 2026-10-06
* [261002] InteractSphere 대신 실제 상호작용 대상 선택으로 아이콘 활성화
* @date 2026-10-02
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
 *		- ViewSphere와 Screen Space 위젯컴포넌트를 OnRegister에서 직접 생성한다.
 *		    ViewSphere     : 아이콘을 보여줄 범위. ViewRadius로 크기를 정한다 (순수 연출값)
 *		    [260730 이전 구조] InteractSphere : 실제 F키가 먹는 범위를 오버랩으로 판정했다.
 *		- Tick도 타이머도 쓰지 않는다. 상태 3개의 조합으로만 결정한다.
 *		    bLocalPlayerInView          : ViewSphere 오버랩이 갱신
 *		    bInteractionAvailable       : 소유 액터가 갱신 (SetInteractionAvailable)
 *		    bInteractionFocused         : 실제 대상 선택 경로가 갱신 (SetInteractionFocused)
 *		  표시 = bLocalPlayerInView && bInteractionAvailable
 *		  활성 = 표시 && bInteractionFocused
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

	bool IsInteractionAvailable() const { return bInteractionAvailable; }

	// 실제 상호작용 대상으로 선택되거나 해제될 때 호출한다.
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetInteractionFocused(bool bInFocused);

	// 루팅여부 설정. 아이콘이 체크표시로 변함
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetLooted(bool bInLooted);

	// 상호작용 기준점의 오프셋(cm). 부모(캐릭터는 메시, 그 외는 루트) 기준 로컬 좌표다.
	// 아이콘 위젯 위치와 호출 알림 위젯의 투영 원점이 이 기준점을 따른다. ViewSphere 중심은 옮기지 않는다.
	// 위젯이 만들어지기 전에 호출해도 값을 보관했다가 생성 시 적용한다.
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetAnchorOffset(const FVector& InOffset);

	// 기준점의 월드 위치. 부모 변환에 오프셋을 적용한 값이며 위젯 생성 여부와 무관하다.
	UFUNCTION(BlueprintPure, Category="Interaction")
	FVector GetAnchorWorldLocation() const;

	// 표시 조건 판정
	static bool ShouldShowIcon(bool bInLocalPlayerInView, bool bInInteractionAvailable);

	// 활성 조건 판정
	static bool ShouldActivateIcon(bool bInShouldShow, bool bInInteractionFocused);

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
	void CreateViewSphere();
	void CreateIconWidget();

	// 표시 거리용 스피어를 만들어 부착까지 끝낸다.
	USphereComponent* CreateSphere(FName ComponentName, float InitialRadius);

	// 소유 액터에서 아이콘과 스피어를 붙일 컴포넌트를 고른다. 캐릭터면 메시, 아니면 루트.
	USceneComponent* ResolveAttachTarget() const;

	// 두 콜백이 공유하는 표시 거리 오버랩 처리부.
	void HandleSphereOverlap(const UPrimitiveComponent* Sphere, const AActor* OtherActor, bool bEntered);

	// 현재 ViewSphere 오버랩으로 bLocalPlayerInView를 맞춘다. 이벤트 없이 기록된 초기 오버랩을 반영하기 위함이다.
	void SyncLocalPlayerInView();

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

	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> IconWidgetComponent;

	// 위젯컴포넌트가 만든 아이콘 위젯 캐시. 표시/숨김은 이 위젯의 SetVisibility로만 제어한다.
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaInteractionIcon> IconWidget;

	bool bLocalPlayerInView = false;
	bool bInteractionFocused = false;
	bool bInteractionAvailable = false;
	bool bLooted = false;

	FVector AnchorOffset = FVector::ZeroVector;
};
