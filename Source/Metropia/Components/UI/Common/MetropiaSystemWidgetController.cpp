/*
* [260921] 시스템 메뉴와 대화 위젯 제어 책임을 시스템 위젯 컨트롤러로 이동
* [260922] UMetropiaOptionWidget 작동 로직을 UMetropiaOptionWidgetController로 분리
* @date 2026-09-21
* @date 2026-09-22
*/

#include "MetropiaSystemWidgetController.h"

#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Metropia/Components/UI/Combat/MetropiaCombatSystemWidgetController.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/UI/Common/Conversation/MetropiaConversationWidget.h"
#include "Metropia/UI/Common/Option/MetropiaOptionWidget.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"
#include "Metropia/UI/Overlay/BaseWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

UMetropiaSystemWidgetController::UMetropiaSystemWidgetController()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UMetropiaSystemWidgetController::InputTagPressed(const FGameplayTag InputTag)
{
	if (!IsShowSystemMenuInput(InputTag))
	{
		return false;
	}

	CreateSystemMenu();
	return true;
}

void UMetropiaSystemWidgetController::CreateSystemMenu()
{
	UBaseWidget* BaseWidget = GetBaseWidget();
	if (!IsValid(BaseWidget))
	{
		UE_LOG(LogTemp, Warning, TEXT("CreateSystemMenu failed: BaseWidget is invalid."));
		return;
	}

	UCommonActivatableWidgetStack* MenuWidgetStack = BaseWidget->GetMenuWidgetStack();
	if (!IsValid(MenuWidgetStack))
	{
		UE_LOG(LogTemp, Warning, TEXT("CreateSystemMenu failed: CommonActivatableWidgetStack is null."));
		return;
	}

	if (!SystemMenuWidget)
	{
		UE_LOG(LogTemp, Warning, TEXT("CreateSystemMenu failed: SystemMenuWidget is null."));
		return;
	}

	if (UMetropiaCombatSystemWidgetController* CombatWidgetController = GetCombatSystemWidgetController())
	{
		CombatWidgetController->SetCombatChaseComponent(false);
	}

	if (UCommonActivatableWidget* ActiveWidget = MenuWidgetStack->GetActiveWidget())
	{
		if (ActiveWidget->IsA(SystemMenuWidget))
		{
			ActiveWidget->ActivateWidget();
			return;
		}
	}

	MenuWidgetStack->AddWidget<UCommonActivatableWidget>(SystemMenuWidget);
	UKismetSystemLibrary::PrintString(GetWorld(), TEXT("SystemMenuCreated!!"));
}

void UMetropiaSystemWidgetController::PlayConversation(const FName SceneId)
{
	UBaseWidget* BaseWidget = GetBaseWidget();
	if (!IsValid(BaseWidget))
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayConversation failed: BaseWidget is invalid."));
		return;
	}

	UCommonActivatableWidgetStack* GameHUDWidgetStack = BaseWidget->GetGameHUDWidgetStack();
	if (!IsValid(GameHUDWidgetStack))
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayConversation failed: CommonActivatableWidgetStack is null."));
		return;
	}

	if (!ConversationWidget)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayConversation failed: ConversationWidget is null."));
		return;
	}

	if (UMetropiaCombatSystemWidgetController* CombatWidgetController = GetCombatSystemWidgetController())
	{
		CombatWidgetController->SetCombatChaseComponent(false);
	}

	UMetropiaConversationWidget* Conversation = Cast<UMetropiaConversationWidget>(GameHUDWidgetStack->GetActiveWidget());
	if (IsValid(Conversation))
	{
		Conversation->ActivateWidget();
	}
	else
	{
		Conversation = GameHUDWidgetStack->AddWidget<UMetropiaConversationWidget>(ConversationWidget);
		if (!IsValid(Conversation))
		{
			UE_LOG(LogTemp, Warning, TEXT("PlayConversation failed: AddWidget returned null. SceneId: %s"), *SceneId.ToString());
			return;
		}
	}

	Conversation->OnConversationFinished.AddUniqueDynamic(this, &ThisClass::HandleConversationFinished);
	ActiveConversationWidget = Conversation;
	Conversation->PlayScene(SceneId);
}

void UMetropiaSystemWidgetController::SetInputMode(const EMetropiaInputMode InputMode)
{
	if (APlayerController* OwningPlayer = GetOwningPlayerController())
	{
		FInputModeUIOnly UIOnly;
		FInputModeGameOnly GameOnly;
		FInputModeGameAndUI GameAndUI;
		GameAndUI.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		GameAndUI.SetHideCursorDuringCapture(false);

		switch (InputMode)
		{
		case EMetropiaInputMode::UIOnly:
			OwningPlayer->SetInputMode(UIOnly);
			break;
		case EMetropiaInputMode::GameOnly:
			OwningPlayer->SetInputMode(GameOnly);
			break;
		case EMetropiaInputMode::GameAndUI:
			OwningPlayer->SetInputMode(GameAndUI);
			break;
		}
	}
	else
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("SetInputMode::PlayerController Not Found!!"));
	}
}

bool UMetropiaSystemWidgetController::IsShowSystemMenuInput(const FGameplayTag InputTag) const
{
	const FGameplayTag TargetInputTag = ShowSystemMenuInputTag.IsValid()
		? ShowSystemMenuInputTag
		: FMetropiaGameplayTags::Get().InputTag_UI_ShowSystemMenu;

	return InputTag.MatchesTagExact(TargetInputTag);
}

APlayerController* UMetropiaSystemWidgetController::GetOwningPlayerController() const
{
	return UMetropiaBlueprintFunctionLibrary::GetOwningPlayerControllerFromContext(GetOwner());
}

UBaseWidget* UMetropiaSystemWidgetController::GetBaseWidget() const
{
	const APlayerController* PlayerController = GetOwningPlayerController();
	const AMetropiaHUD* MetropiaHUD = IsValid(PlayerController) ? Cast<AMetropiaHUD>(PlayerController->GetHUD()) : nullptr;
	return IsValid(MetropiaHUD) ? Cast<UBaseWidget>(MetropiaHUD->WidgetOverlay) : nullptr;
}

UMetropiaCombatSystemWidgetController* UMetropiaSystemWidgetController::GetCombatSystemWidgetController() const
{
	const APlayerController* PlayerController = GetOwningPlayerController();
	return IsValid(PlayerController)
		? PlayerController->FindComponentByClass<UMetropiaCombatSystemWidgetController>()
		: nullptr;
}

void UMetropiaSystemWidgetController::HandleConversationFinished()
{
	if (UMetropiaConversationWidget* Conversation = ActiveConversationWidget.Get())
	{
		Conversation->DeactivateWidget();
	}

	SetInputMode(EMetropiaInputMode::GameAndUI);
	if (UMetropiaCombatSystemWidgetController* CombatWidgetController = GetCombatSystemWidgetController())
	{
		CombatWidgetController->SetCombatChaseComponent(true);
	}

	ActiveConversationWidget.Reset();
}
