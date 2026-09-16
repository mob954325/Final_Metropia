#include "MetropiaEnemyTestGameMode.h"

#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/EnemyTest/MetropiaEnemyTestManagerActor.h"
#include "Metropia/UI/EnemyTest/MetropiaEnemyTestWidget.h"
#include "GameFramework/PlayerController.h"

AMetropiaEnemyTestManagerActor* AMetropiaEnemyTestGameMode::GetEnemyTestManagerActor() const
{
	return EnemyTestManagerActor;
}

void AMetropiaEnemyTestGameMode::BeginPlay()
{
	Super::BeginPlay();
	
	AActor* foundManagerActor = UGameplayStatics::GetActorOfClass(this, AMetropiaEnemyTestManagerActor::StaticClass());
	if (foundManagerActor)
	{
		EnemyTestManagerActor = Cast<AMetropiaEnemyTestManagerActor>(foundManagerActor);		
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemyTest: Place a MetropiaEnemyTestManagerActor in the level. Panel controls will be disabled."));
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}
	if (!EnemyTestWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemyTest: Assign EnemyTestWidgetClass in the GameMode Blueprint."));
		return;
	}
	EnemyTestWidget = CreateWidget<UMetropiaEnemyTestWidget>(PlayerController, EnemyTestWidgetClass);
	if (!EnemyTestWidget)
	{
		UE_LOG(LogTemp, Error, TEXT("EnemyTest: Could not create the test widget."));
		return;
	}
	EnemyTestWidget->SetEnemyTestManager(EnemyTestManagerActor);
	EnemyTestWidget->AddToViewport();

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
}

void AMetropiaEnemyTestGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EnemyTestWidget)
	{
		EnemyTestWidget->SetEnemyTestManager(nullptr);
		EnemyTestWidget->RemoveFromParent();
		EnemyTestWidget = nullptr;
	}
	EnemyTestManagerActor = nullptr;
	Super::EndPlay(EndPlayReason);
}
