#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "MeropiaCookingProgressWidgetComponent.generated.h"

class UMetropiaGuageBar;

/**
 * @brief 오너 조리기구의 진행도를 머리 위 게이지바로 그리는 위젯 컴포넌트.
 * @author 이성호
 * @details 오너는 IMeropiaCookingProgressProviderInterface를 구현해야 한다.
 *          진행 중일 때만 보이며, 숨길 때 게이지 값을 0으로 되돌린다.
 *          갱신은 Tick이 아니라 타이머로 한다 — UWidgetComponent의 TickMode는
 *          위젯이 숨겨지면 틱을 멈출 수 있어 재활성화 순간을 놓칠 수 있다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMeropiaCookingProgressWidgetComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UMeropiaCookingProgressWidgetComponent();

	// 갱신 1회. 타이머 콜백이자 BP·테스트에서 직접 호출하는 진입점이다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Progress")
	void RefreshProgress();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, Category="Cooking|Progress", meta=(ClampMin="0.01"))
	float RefreshIntervalSeconds = 0.05f;

private:
	UMetropiaGuageBar* ResolveGuageBar();
	bool IsProgressActive(AActor* Owner);	
	float GetProgressRatio(AActor* Owner);
	
	const TCHAR* GuageBarWidgetPath = TEXT("/Game/Blueprints/UI/Common/GuageBar/WBP_GuageBar_Horizontal"); // 위젯 위치 강제 지정
	
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaGuageBar> CachedGuageBar;

	FTimerHandle RefreshTimerHandle;

	// 해석 실패 로그를 1회로 제한하고 매 갱신마다 재시도하지 않게 한다.
	bool bGuageBarResolveFailed = false;
};
