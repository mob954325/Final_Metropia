#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/SphereComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Metropia/Actor/Environment/MetropiaElevatorActor.h"
#include "Metropia/UI/Battle/Result/BattleResultActivatableWidget.h"
#include "TimerManager.h"
#include "UObject/Script.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaElevatorTriggerTest,
	"Metropia.Elevator.ExitTriggerActivation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaElevatorTriggerTest::RunTest(const FString& Parameters)
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	AMetropiaElevatorActor* Elevator = World->SpawnActor<AMetropiaElevatorActor>();
	TestFalse(TEXT("Native actor starts locked"), Elevator->IsExitTriggerEnabled());
	TestEqual(TEXT("Native collision disabled"), Elevator->TriggerSphereComponent->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestFalse(TEXT("Native overlap events disabled"), Elevator->TriggerSphereComponent->GetGenerateOverlapEvents());

	// 블루프린트 기본값으로 충돌이 켜져 있어도 시작 시 다시 잠근다.
	Elevator->TriggerSphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Elevator->TriggerSphereComponent->SetGenerateOverlapEvents(true);
	Elevator->PostInitializeComponents();
	Elevator->DispatchBeginPlay();
	TestFalse(TEXT("BeginPlay disables configured collision"), Elevator->IsExitTriggerEnabled());
	TestEqual(TEXT("BeginPlay resets collision"), Elevator->TriggerSphereComponent->GetCollisionEnabled(), ECollisionEnabled::NoCollision);

	APawn* Pawn = World->SpawnActor<APawn>();
	USphereComponent* PawnSphere = NewObject<USphereComponent>(Pawn);
	Pawn->SetRootComponent(PawnSphere);
	Pawn->AddInstanceComponent(PawnSphere);
	PawnSphere->SetSphereRadius(10.f);
	PawnSphere->SetCollisionObjectType(ECC_Pawn);
	PawnSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PawnSphere->SetCollisionResponseToAllChannels(ECR_Overlap);
	PawnSphere->SetGenerateOverlapEvents(true);
	PawnSphere->RegisterComponent();
	Pawn->SetActorLocation(Elevator->GetActorLocation());
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	Controller->SetAsLocalPlayerController();
	Controller->SetPlayerState(World->SpawnActor<APlayerState>());
	Controller->Possess(Pawn);
	Pawn->PostInitializeComponents();
	Pawn->DispatchBeginPlay();
	TestTrue(TEXT("Pawn is player controlled"), Pawn->IsPlayerControlled());
	TestTrue(TEXT("Controller is local"), Controller->IsLocalController());
	Elevator->ResultWidgetClass = UBattleResultActivatableWidget::StaticClass();
	Elevator->ResultDisplayDelay = 100.f;

	// 비활성 상태에서는 외부에서 오버랩 알림이 와도 정산을 시작하지 않는다.
	Elevator->HandleTriggerBeginOverlap(Elevator->TriggerSphereComponent, Pawn, PawnSphere, 0, false, FHitResult());
	TestFalse(TEXT("Disabled trigger ignores overlap"), Elevator->bResultDisplayRequested);
	Elevator->EnableExitTrigger();
	TestTrue(TEXT("Blueprint enable opens trigger"), Elevator->IsExitTriggerEnabled());
	TestEqual(TEXT("Enabled collision queries only"), Elevator->TriggerSphereComponent->GetCollisionEnabled(), ECollisionEnabled::QueryOnly);
	TestTrue(TEXT("Enabled overlap events"), Elevator->TriggerSphereComponent->GetGenerateOverlapEvents());
	TestTrue(TEXT("Player already inside starts settlement"), Elevator->bResultDisplayRequested);
	TestTrue(TEXT("Settlement timer scheduled"), World->GetTimerManager().TimerExists(Elevator->ResultDisplayTimerHandle));
	const FTimerHandle OriginalTimer = Elevator->ResultDisplayTimerHandle;
	Elevator->EnableExitTrigger();
	TestTrue(TEXT("Repeated enable keeps settlement timer"), OriginalTimer == Elevator->ResultDisplayTimerHandle);

	Elevator->DisableExitTrigger();
	Elevator->DisableExitTrigger();
	TestFalse(TEXT("Blueprint disable locks trigger"), Elevator->IsExitTriggerEnabled());
	TestFalse(TEXT("Disabled overlap events"), Elevator->TriggerSphereComponent->GetGenerateOverlapEvents());
	TestEqual(TEXT("Disabled collision"), Elevator->TriggerSphereComponent->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestTrue(TEXT("Disabling preserves requested settlement"), World->GetTimerManager().TimerExists(OriginalTimer));
	Elevator->EnableExitTrigger();
	TestTrue(TEXT("Re-enable does not replace settlement timer"), OriginalTimer == Elevator->ResultDisplayTimerHandle);
	Elevator->Destroy();
	TestFalse(TEXT("EndPlay clears settlement timer"), World->GetTimerManager().TimerExists(OriginalTimer));
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
