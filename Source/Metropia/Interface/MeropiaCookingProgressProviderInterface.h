/**
 * @class : 도마·화구처럼 진행도를 가진 조리기구가 구현하는 인터페이스입니다
 * @details : 진행도를 만드는 쪽(액터)과 그리는 쪽(UMeropiaCookingProgressWidgetComponent)을 분리합니다.
 *            도마는 카운트, 화구는 연속 타이머로 원천이 다르지만 구현부에서만 흡수합니다.
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MeropiaCookingProgressProviderInterface.generated.h"

UINTERFACE(MinimalAPI)
class UMeropiaCookingProgressProviderInterface : public UInterface
{
	GENERATED_BODY()
};

class METROPIA_API IMeropiaCookingProgressProviderInterface
{
	GENERATED_BODY()

public:
	// 0~1 진행도. IsCookingProgressActive()가 거짓이면 값의 의미는 정의하지 않는다.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Cooking|Progress")
	float GetCookingProgressRatio() const;

	// 지금 진행바를 띄워야 하는 상태인가.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Cooking|Progress")
	bool IsCookingProgressActive() const;
};
