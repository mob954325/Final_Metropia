/*
* [261030] 장사 종료 이벤트를 구독해 남은 시간 UI 숨김 및 갱신 중단
* @date 2026-10-30
*/

/*
 * [260922] 손님 스폰 시작 델리게이트를 구독해 남은 시간을 UI에 표시
 * [260922] 남은 시간 비율을 게이지바에 반영
* @date 2026-09-22
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "CookingTimerWidgetController.generated.h"

class AMetropiaCookingCustomerSpawner;
class UCookingMainWidget;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UCookingTimerWidgetController : public UActorComponent
{
	GENERATED_BODY()

public:
	UCookingTimerWidgetController();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleCustomerSpawnStart(float SpawnDuration);

	UFUNCTION()
	void HandleCustomerSpawnEnd();

	void TryBindCustomerSpawner();
	void UpdateRemainTimeText();
	UCookingMainWidget* GetCookingMainWidget();

	TWeakObjectPtr<AMetropiaCookingCustomerSpawner> CachedCustomerSpawner;
	TWeakObjectPtr<UCookingMainWidget> CachedCookingMainWidget;

	FTimerHandle SpawnerResolveTimer;
	FTimerHandle RemainTimeUpdateTimer;
	float SpawnEndTimeSeconds = 0.0f;
	float SpawnDurationSeconds = 0.0f;
};
