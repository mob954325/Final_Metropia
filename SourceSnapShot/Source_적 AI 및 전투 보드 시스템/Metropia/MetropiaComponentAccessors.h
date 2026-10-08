/**
 * @brief : ActorComponent 포인터용 Get/Set 함수를 짧게 선언하기 위한 공통 매크로입니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"

#if UE_BUILD_SHIPPING
#define METROPIA_COMPONENT_ACCESSOR_LOG_INVALID(ActionName, OwnerObject, PropertyNameText, ComponentObject)
#else
#define METROPIA_COMPONENT_ACCESSOR_LOG_INVALID(ActionName, OwnerObject, PropertyNameText, ComponentObject) \
	UE_CLOG(!IsValid(ComponentObject), LogTemp, Warning, TEXT("[MetropiaComponentAccessors] %s %s failed. Owner=%s, Value=%s"), \
		ActionName, PropertyNameText, *GetNameSafe(OwnerObject), *GetNameSafe(ComponentObject))
#endif

#define METROPIA_ACTOR_COMPONENT_WITH_ACCESS(ComponentType, PropertyName, AccessSpecifier) \
public: \
	FORCEINLINE ComponentType* Get##PropertyName() const \
	{ \
		ComponentType* Component = PropertyName; \
		METROPIA_COMPONENT_ACCESSOR_LOG_INVALID(TEXT("Get"), this, TEXT(#PropertyName), Component); \
		return Component; \
	} \
	FORCEINLINE void Set##PropertyName(ComponentType* In##PropertyName) \
	{ \
		if (!IsValid(In##PropertyName)) \
		{ \
			METROPIA_COMPONENT_ACCESSOR_LOG_INVALID(TEXT("Set"), this, TEXT(#PropertyName), In##PropertyName); \
			return; \
		} \
		PropertyName = In##PropertyName; \
	} \
AccessSpecifier:

#define METROPIA_ACTOR_COMPONENT(ComponentType, PropertyName) \
	METROPIA_ACTOR_COMPONENT_WITH_ACCESS(ComponentType, PropertyName, private)

#define METROPIA_ACTOR_COMPONENT_PROTECTED(ComponentType, PropertyName) \
	METROPIA_ACTOR_COMPONENT_WITH_ACCESS(ComponentType, PropertyName, protected)

#define METROPIA_ACTOR_COMPONENT_PUBLIC(ComponentType, PropertyName) \
	METROPIA_ACTOR_COMPONENT_WITH_ACCESS(ComponentType, PropertyName, public)
