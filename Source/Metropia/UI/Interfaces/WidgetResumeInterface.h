// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "WidgetResumeInterface.generated.h"

UINTERFACE(MinimalAPI)
class UWidgetResumeInterface : public UInterface
{
	GENERATED_BODY()
};


class METROPIA_API IWidgetResumeInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	UFUNCTION( BlueprintCallable, BlueprintNativeEvent, Category = "GWidget" )
	void ResumeWidget();
};
