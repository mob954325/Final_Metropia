/*
 * @authors 강성근
 * @details 게임종료 기능 인터페이스
 */

#pragma once

#include "CoreMinimal.h"
#include "WidgetQuitGameInterface.generated.h"

UINTERFACE(MinimalAPI)
class UWidgetQuitGameInterface : public UInterface
{
	GENERATED_BODY()
};

class METROPIA_API IWidgetQuitGameInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "GWidget")
	void QuitGame();
};
