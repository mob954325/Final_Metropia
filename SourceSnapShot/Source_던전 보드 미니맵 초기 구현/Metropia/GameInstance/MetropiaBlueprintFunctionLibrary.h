/**
 * @class : 블루프린트에서 스태틱으로 함수를 사용하기 위한 클래스
 * @details :
 *			기능을 확장하려면 함수를 추가하면 됩니다. 다만 GI에서의 사용과 각 언리얼 함수의 실행 시점을 잘 알아야합니다. 꼬이면 망함
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaBlueprintFunctionLibrary.generated.h"

UCLASS()
class METROPIA_API UMetropiaBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo", meta=(WorldContext="WorldContextObject"))
	static FText GetMetropiaLocalMachineNameText(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo", meta=(WorldContext="WorldContextObject"))
	static FText GetMetropiaLocalUserNameText(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo", meta=(WorldContext="WorldContextObject"))
	static FText GetMetropiaLocalIpAddressText(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo")
	static FText GetMetropiaReplicatedPlayerNameText(const UObject* ContextObject);

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo")
	static FText GetMetropiaReplicatedIpAddressText(const UObject* ContextObject);
};
