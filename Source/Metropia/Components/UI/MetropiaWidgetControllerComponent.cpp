#include "MetropiaWidgetControllerComponent.h"

#include "GameFramework/PlayerController.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"
#include "Metropia/UI/Overlay/BaseWidget.h"

UMetropiaWidgetControllerComponent::UMetropiaWidgetControllerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UMetropiaWidgetControllerComponent::InputTagPressed(const FGameplayTag InputTag)
{
	if (!IsShowSystemMenuInput(InputTag))
	{
		return false;
	}
	
	if (UBaseWidget* BaseWidget = GetBaseWidget())
	{
		BaseWidget->CreateSystemMenu();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("CreateSystemMenu failed: BaseWidget is invalid."));
	}

	return true;
}

bool UMetropiaWidgetControllerComponent::IsShowSystemMenuInput(const FGameplayTag InputTag) const
{
	const FGameplayTag TargetInputTag = ShowSystemMenuInputTag.IsValid()
		? ShowSystemMenuInputTag
		: FMetropiaGameplayTags::Get().InputTag_UI_ShowSystemMenu;

	return InputTag.MatchesTagExact(TargetInputTag);
}

APlayerController* UMetropiaWidgetControllerComponent::GetOwningPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}

UBaseWidget* UMetropiaWidgetControllerComponent::GetBaseWidget() const
{
	const APlayerController* PlayerController = GetOwningPlayerController();
	const AMetropiaHUD* MetropiaHUD = IsValid(PlayerController) ? Cast<AMetropiaHUD>(PlayerController->GetHUD()) : nullptr;
	return IsValid(MetropiaHUD) ? Cast<UBaseWidget>(MetropiaHUD->WidgetOverlay) : nullptr;
}
