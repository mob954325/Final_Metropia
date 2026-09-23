/**
* @class : 인풋 데이터를 정의하는 클래스입니다
* @authors : 이창진
*/

#include "MetropiaInputConfig.h"

#include "InputAction.h"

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

#if WITH_EDITOR
bool UMetropiaInputConfig::AddInputActionEntry(const FGameplayTag& InputTag, const UInputAction* InputAction)
{
	if (!InputTag.IsValid() || !IsValid(InputAction))
	{
		return false;
	}

	for (const FMetropiaInputAction& Entry : InputActions)
	{
		if (Entry.InputTag == InputTag)
		{
			return false;
		}
	}

	FMetropiaInputAction& NewEntry = InputActions.AddDefaulted_GetRef();
	NewEntry.InputTag = InputTag;
	NewEntry.InputAction = InputAction;
	return true;
}
#endif
