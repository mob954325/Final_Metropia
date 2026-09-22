/**
 * @class : 월드에 배치된 액터가 플레이어의 F키 상호작용을 받기 위한 인터페이스입니다
 * @details :
 *				- IMetropiaInteractableInterface(플레이어 자신의 상호작용 몽타주 제공)와는 별개입니다
 *				- 상자, 레버, 미믹 몬스터처럼 "플레이어가 F키를 눌렀을 때 반응해야 하는 월드 오브젝트"가 구현합니다
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MetropiaWorldInteractableInterface.generated.h"

UINTERFACE(MinimalAPI)
class UMetropiaWorldInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

class METROPIA_API IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	// 플레이어가 F키로 상호작용했을 때 호출됩니다. 실제로 상호작용을 처리했으면 true를 반환합니다.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool TryWorldInteract(AActor* Interactor);
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void SetInteractionFocused(AActor* Interactor, bool bFocused);
};
