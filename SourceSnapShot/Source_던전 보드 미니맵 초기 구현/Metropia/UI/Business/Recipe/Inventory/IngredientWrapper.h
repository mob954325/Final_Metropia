// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "../../Data/IngredientData.h"
#include "UObject/Object.h"
#include "IngredientWrapper.generated.h"

/**
 * 인벤토리, 아이템 엔트리위젯에 사용하기위해 만든 임시 UObject 데이터레퍼입니다.
 */
UCLASS()
class METROPIA_API UIngredientWrapper : public UObject
{
	GENERATED_BODY()
	
public:
	// DT 데이터 그대로 들고오기
	FIngredientData ItemData;
};
