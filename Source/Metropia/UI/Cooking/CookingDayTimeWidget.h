/*
* [261120] 일자 표시 형식 하드코딩 한국어를 NSLOCTEXT로 변경(다국어 지원)
* @date 2026-11-20
*/
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CookingDayTimeWidget.generated.h"

class UMeropiaCookingClockSubsystem;
class UTextBlock;
/**
 * @brief UMeropiaCookingClockSubsystem의 시간을 표시하는 위젯
 * @author 이성호
 */
UCLASS()
class METROPIA_API UCookingDayTimeWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:	
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	UFUNCTION(BlueprintCallable, Category="Cooking|Clock")
	void UpdateDay(int32 NewDay);
	
	UFUNCTION(BlueprintCallable, Category="Cooking|Clock")
	void UpdateTimeOfDay(int32 NewMinuteOfDay);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cooking|Clock")
	FText DayTextFormat = NSLOCTEXT("CookingDayTime", "DayFormat", "{0} 일자");
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Components", meta=(BindWidget))
	TObjectPtr<UTextBlock> DayText;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Components", meta=(BindWidget))
	TObjectPtr<UTextBlock> TimeText;
	
private:
	UPROPERTY()
	TObjectPtr<UMeropiaCookingClockSubsystem> CachedClock;

	// 하루 종료음을 울릴지 판단하기 위한 직전 날짜. 0은 아직 한 번도 안 받았다는 뜻.
	int32 CachedDayForSound = 0;
};
