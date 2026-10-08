#include "BaseWidget.h"

#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/Character/MetropiaCombatMouseChasing.h"
#include "Metropia/UI/Common/Option/MetropiaOptionWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UBaseWidget::CreateSystemMenu()
{
	if (!CommonActivatableWidgetStack)
	{
		UE_LOG(LogTemp, Warning, TEXT("CreateSystemMenu failed: CommonActivatableWidgetStack is null."));
		return;
	}

	if (!SystemMenuWidget)
	{
		UE_LOG(LogTemp, Warning, TEXT("CreateSystemMenu failed: SystemMenuWidget is null."));
		return;
	}

	// 인풋모드 변경
	SetInputModeUIOnly();
	SetCombatChaseComponent(false);

	// 이미 최상단에 같은 시스템 메뉴가 떠 있다면 중복 생성 방지
	if (UCommonActivatableWidget* ActiveWidget = CommonActivatableWidgetStack->GetActiveWidget())
	{
		if (ActiveWidget->IsA(SystemMenuWidget))
		{
			ActiveWidget->ActivateWidget();
			return;
		}
	}

	auto NewWidget = CommonActivatableWidgetStack->AddWidget<UMetropiaOptionWidget>(SystemMenuWidget);
	NewWidget->ParentWidgetRef = this;
	UKismetSystemLibrary::PrintString(GetWorld(), TEXT("SystemMenuCreated!!"));
}

void UBaseWidget::SetCombatChaseComponent(const bool bActive)
{
	AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetOwningPlayerPawn());
	if (!IsValid(MetropiaCharacter))
	{
		return;
	}

	UMetropiaCombatMouseChasing* CombatMouseChasingComponent = MetropiaCharacter->FindComponentByClass<UMetropiaCombatMouseChasing>();
	if (!IsValid(CombatMouseChasingComponent))
	{
		return;
	}

	CombatMouseChasingComponent->SetActive(bActive);
}

void UBaseWidget::SetInputModeUIOnly()
{
	if (APlayerController* OwningPlayer = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		OwningPlayer->SetInputMode(InputMode);
	}
}
