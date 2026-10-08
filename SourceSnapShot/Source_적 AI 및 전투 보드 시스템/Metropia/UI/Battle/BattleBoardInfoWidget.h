#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BattleBoardInfoWidget.generated.h"

class UTextBlock;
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
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components", meta = (BindWidget))
	TObjectPtr<UTextBlock> LeftBoardTime;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components", meta = (BindWidget))
	TObjectPtr<UTextBlock> CurrentRound;
};
