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
#include "InputAction.h"
#include "InputTriggers.h"
#include "MetropiaEnhancedInputComponent.generated.h"


UCLASS()
class METROPIA_API UMetropiaEnhancedInputComponent : public UEnhancedInputComponent
{
	GENERATED_BODY()
public:
	template<class UserClass, typename PressedFuncType, typename ReleaseFuncType, typename HeldFuncType>
	void BindInputActions(const UMetropiaInputConfig* InputConfig, UserClass* Object, PressedFuncType PressedFunc, ReleaseFuncType ReleaseFunc, HeldFuncType HeldFunc);

private:
	/** InputAction에 설정된 Explicit 트리거를 하나 찾아서 돌려준다. Chord/Combo 같은 Implicit/Blocker는 제외한다. */
	const UInputTrigger* FindExplicitTrigger(const UInputAction* InputAction);
};

/**
 * @brief 각 액션을 그 액션의 Explicit 트리거에 맞는 ETriggerEvent에만 바인딩한다.
 * @details ETriggerEvent는 트리거가 아니라 액션 단위로 계산되므로, 트리거 종류를 무시하고
 *			Started / Triggered / Completed를 전부 바인딩하면 의미가 어긋난다.
 *			Pressed는 Started와 Triggered가 한 프레임에 함께 와서 Pressed와 Held가 동시에 불리고,
 *			Released는 누를 때 Started, 뗄 때 Triggered가 와서 둘의 의미가 뒤집힌다.
 *			이 두 경우는 Triggered 하나만 연결하고, 나머지(Down / Hold / 트리거 없음)는 세 개를 유지한다.
 *			전제: InputAction 하나에 Explicit 트리거는 하나. 트리거는 IMC가 아니라 IA 애셋에 둔다.
 */
template <class UserClass, typename PressedFuncType, typename ReleaseFuncType, typename HeldFuncType>
void UMetropiaEnhancedInputComponent::BindInputActions(const UMetropiaInputConfig* InputConfig, UserClass* Object, PressedFuncType PressedFunc, ReleaseFuncType ReleaseFunc, HeldFuncType HeldFunc)
{
	check(InputConfig);

	for (const FMetropiaInputAction& action : InputConfig->InputActions)
	{
		if (!action.InputAction || !action.InputTag.IsValid())
		{
			continue;
		}

		const UInputTrigger* ExplicitTrigger = FindExplicitTrigger(action.InputAction);

		if (ExplicitTrigger && ExplicitTrigger->IsA<UInputTriggerPressed>())
		{
			BindAction(action.InputAction, ETriggerEvent::Triggered, Object, PressedFunc, action.InputTag);
			continue;
		}

		if (ExplicitTrigger && ExplicitTrigger->IsA<UInputTriggerReleased>())
		{
			BindAction(action.InputAction, ETriggerEvent::Triggered, Object, ReleaseFunc, action.InputTag);
			continue;
		}

		BindAction(action.InputAction, ETriggerEvent::Started, Object, PressedFunc, action.InputTag);
		BindAction(action.InputAction, ETriggerEvent::Triggered, Object, HeldFunc, action.InputTag);
		BindAction(action.InputAction, ETriggerEvent::Completed, Object, ReleaseFunc, action.InputTag);
	}
}

inline const UInputTrigger* UMetropiaEnhancedInputComponent::FindExplicitTrigger(const UInputAction* InputAction)
{
	const UInputTrigger* FoundTrigger = nullptr;
	int32 ExplicitTriggerCount = 0;

	for (const UInputTrigger* Trigger : InputAction->Triggers)
	{
		if (Trigger && Trigger->GetTriggerType() == ETriggerType::Explicit)
		{
			FoundTrigger = Trigger;
			++ExplicitTriggerCount;
		}
	}

	// Explicit 트리거가 둘 이상이면 어느 쪽이 이벤트를 발생시켰는지 알 수 없어 분류가 불가능하다.
	if (ExplicitTriggerCount > 1)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[MetropiaInput] InputAction [%s]에 Explicit 트리거가 %d개 있어 입력 종류를 특정할 수 없습니다. 하나만 남겨주세요."),
			*GetNameSafe(InputAction),
			ExplicitTriggerCount);
		return nullptr;
	}

	return FoundTrigger;
}