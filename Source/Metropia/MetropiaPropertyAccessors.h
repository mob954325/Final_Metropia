/**
* @brief : 일반 변수용 Get/Set 함수를 짧게 선언하기 위한 공통 매크로입니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"

#define METROPIA_PROPERTY_WITH_ACCESS(ValueType, PropertyName, FunctionName, AccessSpecifier) \
public: \
FORCEINLINE void Set##FunctionName(const ValueType& In##FunctionName) \
{ \
PropertyName = In##FunctionName; \
} \
FORCEINLINE ValueType Get##FunctionName() const \
{ \
return PropertyName; \
} \
AccessSpecifier:

#define METROPIA_PROPERTY(ValueType, PropertyName, FunctionName) \
METROPIA_PROPERTY_WITH_ACCESS(ValueType, PropertyName, FunctionName, private)

#define METROPIA_PROPERTY_PROTECTED(ValueType, PropertyName, FunctionName) \
METROPIA_PROPERTY_WITH_ACCESS(ValueType, PropertyName, FunctionName, protected)

#define METROPIA_PROPERTY_PUBLIC(ValueType, PropertyName, FunctionName) \
METROPIA_PROPERTY_WITH_ACCESS(ValueType, PropertyName, FunctionName, public)