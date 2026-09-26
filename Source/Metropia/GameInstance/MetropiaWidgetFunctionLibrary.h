/*
* [260921] 대화와 조준 추적 호출을 시스템·전투 위젯 컨트롤러로 라우팅
* [260922] 옵션 위젯 컨트롤러 찾기 함수 추가
* [260923] 요리 주문 위젯 컨트롤러 찾기 함수 추가
*/

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaWidgetFunctionLibrary.generated.h"

class APlayerController;
class UBaseWidget;
class UCookingOrderWidgetController;
class UMetropiaCombatSystemWidgetController;
class UMetropiaOptionWidgetController;
class UMetropiaSystemWidgetController;

/**
 *	@brief		위젯에서 쓰이는 함수를 모아놓은 클래스입니다
 *	@author		이창진, 강성근
 *	@details	
 *				로딩바 실행되거나, 토스트 텍스트를 띄우거나, 안내 문구를 띄울때 이 클래스의 함수만 쓰면 되게끔 하려고 합니다
 *				사용할때는 첫 번째 매개변수에 this를 주거나, GetWorld()를 줘야합니다.
 *
 *	@update		[260921] 위젯 관련된 스태틱 BP함수들을 모으는곳으로 승격합니다 - 강성근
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

	// 위젯 추가함수
	// 화면에 PrintString해주는 헬퍼함수
	UFUNCTION(BlueprintCallable, Category = "Metropia|Helper")
	static void PrintStringWithClass(const UObject* CallerObject, const FString& Message);

	// 화면에 대화창 띄우는 함수
	UFUNCTION(BlueprintCallable, Category = "Metropia|Widget")
	static bool PlayConversation(FName SceneId, APlayerController* PC = nullptr);

	// 베이스위젯 불러오는 함수
	UFUNCTION(BlueprintCallable, Category="Metropia|Widget")
	static UBaseWidget* GetBaseWidget(UObject* WorldContextObject);

	// 시스템 컨트롤러 찾기함수
	UFUNCTION(BlueprintCallable, Category="Metropia|Widget")
	static UMetropiaSystemWidgetController* GetWidgetControllerComponent(UObject* ContextObject);

	// 옵션 위젯 컨트롤러 찾기함수
	UFUNCTION(BlueprintCallable, Category="Metropia|Widget")
	static UMetropiaOptionWidgetController* GetOptionWidgetControllerComponent(UObject* ContextObject);

	// 전투 컨트롤러 찾기함수
	UFUNCTION(BlueprintCallable, Category="Metropia|Widget")
	static UMetropiaCombatSystemWidgetController* GetCombatWidgetControllerComponent(UObject* ContextObject);

	// 요리 주문 위젯 컨트롤러 찾기함수
	UFUNCTION(BlueprintCallable, Category="Metropia|Widget")
	static UCookingOrderWidgetController* GetCookingOrderWidgetController(UObject* ContextObject);

	// 전투 컨트롤러를 통한 마우스 조준 추적 활성 여부 설정 함수
	UFUNCTION(BlueprintCallable, Category="Metropia|Widget")
	static void SetCombatChaseComponent(UObject* WorldContextObject, bool InActive);
};
