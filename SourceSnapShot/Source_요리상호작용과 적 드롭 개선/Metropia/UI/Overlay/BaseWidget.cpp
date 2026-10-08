/*
* [260729] PlayConversation 구현. WidgetStack_GameHUDStack에 대화 위젯을 올리고 PlayScene을 호출한다
* [260729] OnConversationFinished에 HandleConversationFinished 연결. 대사가 끝나면 위젯을 비활성화한다
* @date 2026-07-29
*/

#include "BaseWidget.h"

#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/Character/MetropiaCombatMouseChasing.h"
#include "Metropia/UI/Common/Conversation/MetropiaConversationWidget.h"
#include "Metropia/UI/Common/Option/MetropiaOptionWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UBaseWidget::CreateSystemMenu()
{
	if (!WidgetStack_MenuStack)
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
	if (UCommonActivatableWidget* ActiveWidget = WidgetStack_MenuStack->GetActiveWidget())
	{
		if (ActiveWidget->IsA(SystemMenuWidget))
		{
			ActiveWidget->ActivateWidget();
			return;
		}
	}

	auto NewWidget = WidgetStack_MenuStack->AddWidget<UMetropiaOptionWidget>(SystemMenuWidget);
	NewWidget->ParentWidgetRef = this;
	UKismetSystemLibrary::PrintString(GetWorld(), TEXT("SystemMenuCreated!!"));
}

void UBaseWidget::PlayConversation(const FName SceneId)
{
	if (!WidgetStack_GameHUDStack)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayConversation failed: CommonActivatableWidgetStack is null."));
		return;
	}

	if (!ConversationWidget)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayConversation failed: ConversationWidget is null."));
		return;
	}

	// 마우스 움직임 정지
	SetCombatChaseComponent(false);
	
	// 대화 위젯이 이미 최상단에 떠 있다면 새로 쌓지 않고 재사용한다
	UMetropiaConversationWidget* Conversation = Cast<UMetropiaConversationWidget>(WidgetStack_GameHUDStack->GetActiveWidget());
	if (Conversation)
	{
		Conversation->ActivateWidget();
	}
	else
	{
		Conversation = WidgetStack_GameHUDStack->AddWidget<UMetropiaConversationWidget>(ConversationWidget);
		if (!IsValid(Conversation))
		{
			UE_LOG(LogTemp, Warning, TEXT("PlayConversation failed: AddWidget returned null. SceneId: %s"), *SceneId.ToString());
			return;
		}
	}

	// 대사가 끝나면 스택에서 내려가도록 연결한다. PlayScene이 곧바로 끝내는 경우도 있어 재생 전에 연결한다
	Conversation->OnConversationFinished.AddUniqueDynamic(this, &UBaseWidget::HandleConversationFinished);
	ActiveConversationWidget = Conversation;

	Conversation->PlayScene(SceneId);
}

void UBaseWidget::HandleConversationFinished()
{
	if (UMetropiaConversationWidget* Conversation = ActiveConversationWidget.Get())
	{
		Conversation->DeactivateWidget();
	}
	
	FInputModeGameAndUI InputModeData;
	InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputModeData.SetHideCursorDuringCapture(false);
	
	GetOwningPlayer()->SetInputMode(InputModeData);
	SetCombatChaseComponent(true);
	ActiveConversationWidget.Reset();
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
