/**
 * @class 경영 창고(인벤토리) BP라이브러리
 * @authors 강성근
 */
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BusinessStorageFunctionLibrary.generated.h"

class UBusinessStorageController;
class UBusinessItemWrapperBase;

UCLASS()
class METROPIA_API UBusinessStorageFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="Business|Storage", meta=(WorldContext="ContextObject"))
	static UBusinessStorageController* GetStorageController(UObject* ContextObject, bool& Check);

	UFUNCTION(BlueprintCallable, Category="Business|Storage", meta=(WorldContext="ContextObject"))
	static void GetPlayerInventoryItemWrappers(
		UObject* ContextObject,
		TArray<UBusinessItemWrapperBase*>& OutItemWrappers,
		bool& Check);

private:
	static APlayerController* ResolvePlayerController(UObject* ContextObject);
};
