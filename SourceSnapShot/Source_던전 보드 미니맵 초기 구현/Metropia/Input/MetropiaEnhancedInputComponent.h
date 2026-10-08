/**
 * @brief : 우리 게임에서 쓰는 인풋을 정의하기 위한 클래스입니다
 * @details :
 * 여기서 왜 템플릿 함수를 따로 지정하나요?
 *			1. 많은 인풋이 있다고 해봅시다. 그러면 다음과 같은 함수를 매번 실행해야 합니다
 *
					BindAction(IA_LMB, ETriggerEvent::Started, this, &ThisClass::AbilityInputTagPressed, InputTag_LMB);
					BindAction(IA_LMB, ETriggerEvent::Completed, this, &ThisClass::AbilityInputTagReleased, InputTag_LMB);
					BindAction(IA_LMB, ETriggerEvent::Triggered, this, &ThisClass::AbilityInputTagHeld, InputTag_LMB);

					BindAction(IA_RMB, ETriggerEvent::Started, this, &ThisClass::AbilityInputTagPressed, InputTag_RMB);
					BindAction(IA_RMB, ETriggerEvent::Completed, this, &ThisClass::AbilityInputTagReleased, InputTag_RMB);
					BindAction(IA_RMB, ETriggerEvent::Triggered, this, &ThisClass::AbilityInputTagHeld, InputTag_RMB);

					BindAction(IA_1, ETriggerEvent::Started, this, &ThisClass::AbilityInputTagPressed, InputTag_1);
					...

 *			2. 이를 해결하고자 다음처럼 한 줄로 써버리려는 겁니다
 *					MetropiaInputComponent->BindAbilityActions(InputConfig, this, ...);
 * @authors : 이창진
 */


#pragma once

#include "CoreMinimal.h"
#include "MetropiaInputConfig.h"
#include "EnhancedInputComponent.h"
#include "MetropiaEnhancedInputComponent.generated.h"


UCLASS()
class METROPIA_API UMetropiaEnhancedInputComponent : public UEnhancedInputComponent
{
	GENERATED_BODY()
public:
	template<class UserClass, typename PressedFuncType, typename ReleaseFuncType, typename HeldFuncType>
	void BindInputActions(const UMetropiaInputConfig* InputConfig, UserClass* Object, PressedFuncType PressedFunc, ReleaseFuncType ReleaseFunc, HeldFuncType HeldFunc);
};

template <class UserClass, typename PressedFuncType, typename ReleaseFuncType, typename HeldFuncType>
void UMetropiaEnhancedInputComponent::BindInputActions(const UMetropiaInputConfig* InputConfig, UserClass* Object, PressedFuncType PressedFunc, ReleaseFuncType ReleaseFunc, HeldFuncType HeldFunc)
{
	check(InputConfig);

	for (const FMetropiaInputAction action : InputConfig->InputActions)
	{
		if (action.InputAction && action.InputTag.IsValid())
		{
			if (PressedFunc)
			{
				BindAction(action.InputAction, ETriggerEvent::Started, Object, PressedFunc, action.InputTag);
			}

			if (ReleaseFunc)
			{
				BindAction(action.InputAction, ETriggerEvent::Completed, Object, ReleaseFunc, action.InputTag);
			}

			if (HeldFunc)
			{
				BindAction(action.InputAction, ETriggerEvent::Triggered, Object, HeldFunc, action.InputTag);
			}
		}
	}
}
