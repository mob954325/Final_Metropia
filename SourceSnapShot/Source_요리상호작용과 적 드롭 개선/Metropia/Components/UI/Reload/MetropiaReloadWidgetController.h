/*
* [260812] 장전 위젯 컨트롤러 컴포넌트 작성: State.Reloading 태그 구독
* [260812] 장전 시작/종료에 맞춘 조준선 아트 교체와 복원 추가
* [260812] 남은 시간 비율(1→0) 계산을 이 컨트롤러가 직접 하도록 추가
* [260812] 장전 위젯 트리의 ThrottleBar를 찾아 틱별로 SetProgress 반영
*/

/**
 * @class : 장전 중 조준선을 장전 위젯으로 바꾸고 남은 시간을 스로틀바에 채우는 컨트롤러 컴포넌트
 * @author : 강성근
 * @details :
 *		- PlayerController에 붙는 로컬 전용 UI 컴포넌트다.
 *		- 장전 시작/종료는 소유 폰 ASC의 State.Reloading 태그 카운트 변화로 안다.
 *		- 폰 교체는 매 틱 폴링이 아니라 OnPossessedPawnChanged 델리게이트로 감지해 재구독한다.
 * @date 2026-08-12
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "TimerManager.h"
#include "MetropiaReloadWidgetController.generated.h"

class APawn;
class APlayerController;
class UAbilitySystemComponent;
class UMetropiaCrosshairWidget;
class UMetropiaReloadAbility;
class UMetropiaThrottleBarWidget;
class UUserWidget;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class METROPIA_API UMetropiaReloadWidgetController : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UMetropiaReloadWidgetController();

	// 남은 시간 비율(1→0)을 계산한다. 0~1로 클램프된다.
	static float CalculateRemainingRatio(float Duration, float ElapsedTime);

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 장전 중 조준선 아트로 쓸 위젯 클래스.
	UPROPERTY(EditDefaultsOnly, Category="Metropia|Reload")
	TSubclassOf<UUserWidget> ReloadWidgetClass;

	// 스로틀바 갱신 주기(초). 장전 어빌리티의 중앙 진행바 갱신 주기와 같은 값을 기본으로 둔다.
	UPROPERTY(EditDefaultsOnly, Category="Metropia|Reload", meta=(ClampMin="0.01"))
	float UpdateInterval = 0.01f;

private:
	APlayerController* GetOwningPlayerController() const;

	// 소유 컨트롤러의 OnPossessedPawnChanged에 1회 바인딩한다. 최초 구독도 이 안에서 1회 수행한다.
	void BindPossessedPawnChanged();

	// 현재 소유 폰의 ASC를 해석해, 이전 구독 대상과 다르면 State.Reloading을 재구독한다.
	void RefreshReloadSubscription();
	void UnregisterReloadTagEvent();

	// OnPossessedPawnChanged 콜백. 폰 교체/리스폰 시 태그 구독을 갱신한다.
	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	// State.Reloading 카운트 변화 콜백. NewCount > 0 장전 시작, 0 장전 종료.
	void OnReloadingTagChanged(const FGameplayTag Tag, int32 NewCount);

	// 소유 컨트롤러 HUD의 UBattleMainWidget에서 조준선 위젯을 얻는다. HUD가 아직 없으면 nullptr.
	UMetropiaCrosshairWidget* GetCrosshairWidget();

	// 조준선 아트를 장전 위젯으로 강제한다. 이전 아트는 조준선 위젯이 스스로 재계산하므로 캐싱하지 않는다.
	void BeginReloadDisplay();

	// 아트 강제를 풀어 무기 Fragment/기본 아트로 되돌린다.
	void EndReloadDisplay();

	// 구독해 둔 ASC에서 장전 어빌리티 인스턴스를 찾는다. 없으면 nullptr.
	UMetropiaReloadAbility* FindReloadAbility() const;

	// 장전 위젯 트리에서 이름이 "ThrottleBar"인 위젯을 찾아 캐스팅한다. 없으면 nullptr.
	static UMetropiaThrottleBarWidget* FindThrottleBar(UUserWidget* ReloadWidget);

	// 갱신 타이머 콜백. 어빌리티의 진행 정보를 CalculateRemainingRatio에 넣어 스로틀바에 반영한다.
	void UpdateThrottleBar();

	// State.Reloading을 구독한 ASC. EndPlay에서 해제하기 위해 보관한다.
	TWeakObjectPtr<UAbilitySystemComponent> ReloadTagAbilitySystemComponent;
	FDelegateHandle ReloadTagDelegateHandle;

	// OnPossessedPawnChanged를 바인딩한 컨트롤러. EndPlay에서 해제하기 위해 보관한다.
	TWeakObjectPtr<APlayerController> BoundPawnChangeController;

	// 장전 표시가 켜져 있는지. 태그 이벤트가 중복으로 와도 교체/복원을 한 번씩만 하기 위해 둔다.
	bool bDisplayActive = false;

	// 교체한 장전 위젯 안의 스로틀바. 장전 종료 시 비운다.
	TWeakObjectPtr<UMetropiaThrottleBarWidget> ActiveThrottleBar;

	// 진행 정보를 읽을 장전 어빌리티. 장전 시작마다 다시 찾는다.
	TWeakObjectPtr<UMetropiaReloadAbility> CachedReloadAbility;

	FTimerHandle UpdateTimerHandle;
};
