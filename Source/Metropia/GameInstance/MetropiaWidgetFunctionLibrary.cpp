/*
* [260921] 대화와 조준 추적 호출을 시스템·전투 위젯 컨트롤러로 라우팅
* [260922] 옵션 위젯 컨트롤러 찾기 함수 추가
* [260923] 요리 주문 위젯 컨트롤러 찾기 함수 추가
* @date 2026-09-21
* @date 2026-09-22
* @date 2026-09-23
*/

// Fill out your copyright notice in the Description page of Project Settings.

#include "MetropiaWidgetFunctionLibrary.h"

#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Metropia/Components/UI/Combat/MetropiaCombatSystemWidgetController.h"
#include "Metropia/Components/UI/Common/MetropiaOptionWidgetController.h"
#include "Metropia/Components/UI/Common/MetropiaSystemWidgetController.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/Player/Cooking/MeropiaCookingPlayerController.h"
#include "Metropia/UI/Battle/BattleMainWidget.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"
#include "Metropia/UI/Overlay/BaseWidget.h"

void UMetropiaWidgetFunctionLibrary::UBattleMainWidget_UpdateProcessWaiting(UObject* ContextObject, const float Percent,
	const int32 RemainingSeconds)
{
	if (UBattleMainWidget* BattleMainWidget = UMetropiaBlueprintFunctionLibrary::GetBattleMainWidget(ContextObject))
	{
		BattleMainWidget->UpdateProcessWaiting(FMath::Clamp(Percent, 0.0f, 1.0f), FMath::Max(0, RemainingSeconds));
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

void UMetropiaWidgetFunctionLibrary::PrintStringWithClass(const UObject* CallerObject, const FString& Message)
{
	// 개발 막바지 기능제거
	// if (!IsValid(CallerObject))
	// {
	// 	return;
	// }
	//
	// const FString ClassName = CallerObject->GetClass()->GetName();
	// const FString PrintMessage = FString::Printf(TEXT("%s::%s"), *ClassName, *Message);
	// if (!ClassName.IsEmpty())
	// {
	// 	UKismetSystemLibrary::PrintString(
	// 		CallerObject,
	// 		PrintMessage,
	// 		true,
	// 		true);
	// }
}

bool UMetropiaWidgetFunctionLibrary::PlayConversation(FName SceneId, APlayerController* PC)
{
	if (!IsValid(PC))
	{
		UWorld* PlayWorld = IsValid(GEngine) ? GEngine->GetCurrentPlayWorld() : nullptr;
		if (IsValid(PlayWorld))
		{
			PC = UGameplayStatics::GetPlayerController(PlayWorld, 0);
		}
	}

	if (!IsValid(PC))
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayConversation : PlayerController is invalid."));
		return false;
	}

	if (UMetropiaSystemWidgetController* WidgetController = GetWidgetControllerComponent(PC))
	{
		WidgetController->PlayConversation(SceneId);
		return true;
	}

	UE_LOG(LogTemp, Warning, TEXT("PlayConversation : SystemWidgetController is invalid."));
	return false;
}

UBaseWidget* UMetropiaWidgetFunctionLibrary::GetBaseWidget(UObject* WorldContextObject)
{
	if (APlayerController* PC = UMetropiaBlueprintFunctionLibrary::GetOwningPlayerControllerFromContext(WorldContextObject))
	{
		if (AMetropiaHUD* HUD = Cast<AMetropiaHUD>(PC->GetHUD()))
		{
			if (UBaseWidget* Widget = Cast<UBaseWidget>(HUD->WidgetOverlay))
			{
				return Widget;
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("GetBaseWidget : BaseWidget Not Found. Maybe HUD Widget class is not derived from BaseWidget"));
	return nullptr;
}

UMetropiaSystemWidgetController* UMetropiaWidgetFunctionLibrary::GetWidgetControllerComponent(UObject* ContextObject)
{
	if (APlayerController* PC = UMetropiaBlueprintFunctionLibrary::GetOwningPlayerControllerFromContext(ContextObject))
	{
		if (UMetropiaSystemWidgetController* ControllerComponent = PC->GetComponentByClass<UMetropiaSystemWidgetController>())
		{
			return ControllerComponent;
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("GetWidgetControllerComponent : WidgetControllerComponent Not Found."));
	return nullptr;
}

UMetropiaOptionWidgetController* UMetropiaWidgetFunctionLibrary::GetOptionWidgetControllerComponent(UObject* ContextObject)
{
	if (APlayerController* PC = UMetropiaBlueprintFunctionLibrary::GetOwningPlayerControllerFromContext(ContextObject))
	{
		if (UMetropiaOptionWidgetController* ControllerComponent = PC->GetComponentByClass<UMetropiaOptionWidgetController>())
		{
			return ControllerComponent;
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("GetOptionWidgetControllerComponent : OptionWidgetControllerComponent Not Found."));
	return nullptr;
}

UMetropiaCombatSystemWidgetController* UMetropiaWidgetFunctionLibrary::GetCombatWidgetControllerComponent(UObject* ContextObject)
{
	if (APlayerController* PC = UMetropiaBlueprintFunctionLibrary::GetOwningPlayerControllerFromContext(ContextObject))
	{
		if (UMetropiaCombatSystemWidgetController* ControllerComponent =
			PC->GetComponentByClass<UMetropiaCombatSystemWidgetController>())
		{
			return ControllerComponent;
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("GetCombatWidgetControllerComponent : CombatWidgetControllerComponent Not Found."));
	return nullptr;
}

UCookingOrderWidgetController* UMetropiaWidgetFunctionLibrary::GetCookingOrderWidgetController(UObject* ContextObject)
{
	if (IsValid(ContextObject))
	{
		if (AMeropiaCookingPlayerController* PC = Cast<AMeropiaCookingPlayerController>(
			UGameplayStatics::GetPlayerController(ContextObject, 0)))
		{
			return PC->GetCookingOrderWidgetController();
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("GetCookingOrderWidgetController : CookingOrderWidgetController Not Found."));
	return nullptr;
}

void UMetropiaWidgetFunctionLibrary::SetCombatChaseComponent(UObject* WorldContextObject, const bool InActive)
{
	if (UMetropiaCombatSystemWidgetController* CombatWidgetController =
		GetCombatWidgetControllerComponent(WorldContextObject))
	{
		CombatWidgetController->SetCombatChaseComponent(InActive);
	}
}
