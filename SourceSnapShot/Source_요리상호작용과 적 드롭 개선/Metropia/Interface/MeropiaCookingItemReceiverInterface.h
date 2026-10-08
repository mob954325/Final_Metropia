/**
 * @class : 도마·손님 테이블처럼 아이템(월드 액터)이 도착하면 받아들일지 판정하는 액터가 구현하는 인터페이스입니다
 * @details : IMetropiaWorldInteractableInterface(플레이어의 F키 입력)와는 별개입니다.
 *            이건 아이템 쪽이 주체가 되는 판정입니다 (놓인 아이템, 던져서 도착한 아이템 등).
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MeropiaCookingItemReceiverInterface.generated.h"

UINTERFACE(MinimalAPI)
class UMeropiaCookingItemReceiverInterface : public UInterface
{
	GENERATED_BODY()
};

class METROPIA_API IMeropiaCookingItemReceiverInterface
{
	GENERATED_BODY()

public:
	// ItemActor를 받아들일지 판정한다. 실제로 받아들였으면 true를 반환한다.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool TryReceiveItem(AActor* ItemActor);
};
