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


#include "MetropiaEnhancedInputComponent.h"
