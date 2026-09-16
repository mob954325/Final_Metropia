/**
 * @class 경영에 사용되는 아이템들의 타입들
 * @authors 강성근
 */

#pragma once

UENUM(BlueprintType)
enum EBusinessItemType : uint8
{
	None UMETA(DisplayName="None"),
	
	BusinessItemType_Ingredient,
	BusinessItemType_Food,
	BusinessItemType_Customer,
	BusinessItemType_End,
	
	Count UMETA(Hidden)
};