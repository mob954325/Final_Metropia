/**
* @class : 인풋 데이터를 정의하는 클래스입니다
* @authors : 이창진
*/

#include "MetropiaInputConfig.h"

const UInputAction* UMetropiaInputConfig::FindInputActionForTag(const FGameplayTag& InputTag, bool bLogNotFound) const
{
	for (const FMetropiaInputAction& action : InputActions)
	{
		if (action.InputAction && action.InputTag == InputTag)
		{
			return action.InputAction;
		}
	}

	if (bLogNotFound)
	{
		UE_LOG(LogTemp, Error, TEXT("Do not find Input Action for Input Tag"));
	}

	return nullptr;
}
