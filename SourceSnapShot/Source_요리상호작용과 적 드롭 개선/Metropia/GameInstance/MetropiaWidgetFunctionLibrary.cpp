// Fill out your copyright notice in the Description page of Project Settings.


#include "MetropiaWidgetFunctionLibrary.h"
#include "MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Battle/BattleMainWidget.h"

void UMetropiaWidgetFunctionLibrary::UBattleMainWidget_UpdateProcessWaiting(UObject* ContextObject, float Percent, int32 RemainingSeconds)
{
	if (UBattleMainWidget* BattleMainWidget = UMetropiaBlueprintFunctionLibrary::GetBattleMainWidget(ContextObject))
	{
		BattleMainWidget->UpdateProcessWaiting(FMath::Clamp(Percent, 0.0f, 1.0f), FMath::Max(0, RemainingSeconds)
		);
	}
}

void UMetropiaWidgetFunctionLibrary::UBattleMainWidget_HideProcessWaiting(UObject* ContextObject)
{
	if (UBattleMainWidget* BattleMainWidget = UMetropiaBlueprintFunctionLibrary::GetBattleMainWidget(ContextObject))
	{
		BattleMainWidget->HideProcessWaiting();
	}
}

void UMetropiaWidgetFunctionLibrary::UBattleMainWidget_ShowProcessWaiting(UObject* ContextObject, const FText& ProcessLabel)
{
	if (UBattleMainWidget* BattleMainWidget = UMetropiaBlueprintFunctionLibrary::GetBattleMainWidget(ContextObject))
	{
		BattleMainWidget->ShowProcessWaiting(ProcessLabel);
	}
}

void UMetropiaWidgetFunctionLibrary::UBattleMainWidget_SetText_TextBlock_Map(UObject* ContextObject, const FText& Text)
{
	if (UBattleMainWidget* BattleMainWidget = UMetropiaBlueprintFunctionLibrary::GetBattleMainWidget(ContextObject))
	{
		BattleMainWidget->SetText_TextBlock_Map(Text);
	}
}

void UMetropiaWidgetFunctionLibrary::UBattleMainWidget_SetImage_Image_MapIcon(UObject* ContextObject, UTexture2D* Texture2D)
{
	if (UBattleMainWidget* BattleMainWidget = UMetropiaBlueprintFunctionLibrary::GetBattleMainWidget(ContextObject))
	{
		BattleMainWidget->SetImage_Image_MapIcon(Texture2D);
	}
}
