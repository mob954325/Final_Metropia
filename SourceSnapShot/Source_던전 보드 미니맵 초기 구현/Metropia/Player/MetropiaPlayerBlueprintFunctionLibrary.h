/**
 * @class 플레이어 BP라이브러리 클래스입니다.
 * @brief BP에서의 Cast의 복잡성을 덜기위해 사용중입니다.
 * @authors 강성근
 * @UPDATE_260511 : nullptr 반환으론 충분하지 않다는 피드백 반영, bool값 출력함
 */

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaPlayerBlueprintFunctionLibrary.generated.h"

class UTextureRenderTarget2D;
class USceneCaptureComponent2D;

UCLASS()
class METROPIA_API UMetropiaPlayerBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	
	// 로컬플레이어의 렌더텍스쳐 Get함수
	UFUNCTION(BlueprintPure, Category = "MetropiaCharacter|Widget")
	static UTextureRenderTarget2D* GetLocalRenderTexture(const APawn* MetropiaCharacter, bool& CheckOut);
	
	// 로컬플레이어의 씬캡쳐 Get함수
	UFUNCTION(BlueprintPure, Category = "MetropiaCharacter|Widget")
	static USceneCaptureComponent2D* GetSceneCaptureComponent2D(const APawn* MetropiaCharacter, bool& CheckOut);
};
