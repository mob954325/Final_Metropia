/*
* [260928] 보드 타이머를 누적 시간으로 표시하고 색상 변경 로직을 주석 처리
*/
// @date 2026-09-28
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BattleBoardInfoWidget.generated.h"

class UTextBlock;
class AMetropiaDungeonGameState;

// 남은 시간(초) 임계값과 그 이하일 때 적용할 텍스트 색상 한 쌍
USTRUCT(BlueprintType)
struct FBoardTimeColorStep
{
	GENERATED_BODY()

	// 남은 시간(초)이 이 값 이하로 내려가면 아래 색상을 적용
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0"))
	int32 StepTime = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor TextColor = FLinearColor::White;
};

/**
 * @brief 보드 정보를 보여주는 위젯
 * @author 이성호
 * @details 타이머, 라운드 수 등등 보드 정보를 보여준다.
 *			생성될 때 GS를 찾아서 알맞는 이벤트에 바인딩한다.
 */
UCLASS()
class METROPIA_API UBattleBoardInfoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;

	UFUNCTION(BlueprintCallable)
	void UpdateLeftBoardTime(int32 currTime);

	UFUNCTION(BlueprintCallable)
	void UpdateCurrnetRound(int32 currRound);

	// 현재 색상 변경 기능은 사용하지 않으며 설정값은 보존한다.
	// 남은 시간 구간별 텍스트 색상. 어느 임계값에도 해당하지 않으면 DefaultTimeColor 사용
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board|Time")
	TArray<FBoardTimeColorStep> TimeColorSteps;

	// 어떤 구간에도 해당하지 않을 때 사용할 기본 색상
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board|Time")
	FLinearColor DefaultTimeColor = FLinearColor::White;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components", meta = (BindWidget))
	TObjectPtr<UTextBlock> LeftBoardTime;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components", meta = (BindWidget))
	TObjectPtr<UTextBlock> CurrentRound;
	
private:
	/*
	// 최대 제한시간을 조회하기 위해 캐시한 GameState
	UPROPERTY()
	TObjectPtr<AMetropiaDungeonGameState> CachedGameState;
	*/

	/*
	// 남은 시간 구간에 맞는 텍스트 색상 결정 (해당 구간 중 가장 낮은 임계값 우선, 없으면 기본색)
	FLinearColor ResolveTimeColor(int32 leftTime) const;
	*/
};
