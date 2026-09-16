#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaWidgetFunctionLibrary.generated.h"

/**
 *	@brief		위젯에서 쓰이는 함수를 모아놓은 클래스입니다
 *	@author		이창진
 *	@details	
 *				로딩바 실행되거나, 토스트 텍스트를 띄우거나, 안내 문구를 띄울때 이 클래스의 함수만 쓰면 되게끔 하려고 합니다
 *				사용할때는 첫 번째 매개변수에 this를 주거나, GetWorld()를 줘야합니다.
 */
UCLASS()
class METROPIA_API UMetropiaWidgetFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category="Metropia|WidgetProcess")
	static void UBattleMainWidget_UpdateProcessWaiting(UObject* ContextObject, float Percent, int32 RemainingSeconds);
	
	UFUNCTION(BlueprintCallable, Category="Metropia|WidgetProcess")
	static void UBattleMainWidget_HideProcessWaiting(UObject* ContextObject);
	
	// ProcessLabel: 이 진행바가 무슨 작업인지("제작", "장전", "회복" 등)
	UFUNCTION(BlueprintCallable, Category="Metropia|WidgetProcess")
	static void UBattleMainWidget_ShowProcessWaiting(UObject* ContextObject, const FText& ProcessLabel);
	
	UFUNCTION(BlueprintCallable, Category="Metropia|WidgetProcess")
	static void UBattleMainWidget_SetText_TextBlock_Map(UObject* ContextObject, const FText& Text);
	
	UFUNCTION(BlueprintCallable, Category="Metropia|WidgetProcess")
	static void UBattleMainWidget_SetImage_Image_MapIcon(UObject* ContextObject, UTexture2D* Texture2D);
	
};
