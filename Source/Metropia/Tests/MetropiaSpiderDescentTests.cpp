#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include <limits>
#include "CableComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/SkeletalMesh.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Enum.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Float.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "BehaviorTree/Composites/BTComposite_Sequence.h"
#include "BehaviorTree/Tasks/BTTask_Wait.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Metropia/AI/MetropiaEnemyCeilingSpiderAIController.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/Character/Enemy/MetropiaSpiderDescentComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCeilingSpider.h"
#include "UObject/Script.h"
#include "UObject/UnrealType.h"
#include "Serialization/BitWriter.h"
#include "Serialization/BitReader.h"

namespace MetropiaSpiderDescentTests
{
struct FWorld
{
	FEditorScriptExecutionGuard ScriptGuard;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	AMetropiaEnemyCeilingSpider* Spider = nullptr;
	UMetropiaSpiderDescentComponent* Descent = nullptr;
	UCableComponent* Cable = nullptr;
	AMetropiaCharacter* Player = nullptr;
	AMetropiaEnemyCeilingSpiderAIController* AI = nullptr;

	FWorld(bool bFloor = true, FRotator HangingRotation = FRotator(0.f, 0.f, 180.f), FRotator ActorRotation = FRotator::ZeroRotator)
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		World->CreateAISystem();
		if (bFloor)
		{
			AddBlock(FVector(0.f, 0.f, -25.f), FVector(1500.f, 1500.f, 25.f));
		}
		Spider = World->SpawnActor<AMetropiaEnemyCeilingSpider>(FVector(0.f, 0.f, 600.f), ActorRotation);
		Spider->GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
		Spider->GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		Spider->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		Descent = Spider->SpiderDescentComponent;
		Cable = Spider->WebCable;
		Descent->WebSocketName = NAME_None;
		Descent->HangingRotation = HangingRotation;
		Descent->bUseCeilingDescent = true;
		Spider->SpawnDefaultController();
		AI = Cast<AMetropiaEnemyCeilingSpiderAIController>(Spider->GetController());
		if (AI)
		{
			// 실제 거미 컨트롤러를 사용하되 다른 전투 태스크는 실행하지 않는다.
			UBehaviorTree* Tree = NewObject<UBehaviorTree>();
			Tree->BlackboardAsset = NewObject<UBlackboardData>(Tree);
			AddKey(Tree, TEXT("Player"), NewObject<UBlackboardKeyType_Object>(Tree->BlackboardAsset));
			AddKey(Tree, TEXT("TargetPosition"), NewObject<UBlackboardKeyType_Vector>(Tree->BlackboardAsset));
			AddKey(Tree, TEXT("Distance"), NewObject<UBlackboardKeyType_Float>(Tree->BlackboardAsset));
			UBlackboardKeyType_Enum* StateKey = NewObject<UBlackboardKeyType_Enum>(Tree->BlackboardAsset);
			StateKey->EnumType = StaticEnum<EEnemyState>();
			AddKey(Tree, TEXT("State"), StateKey);
			Tree->RootNode = NewObject<UBTComposite_Sequence>(Tree);
			FBTCompositeChild Child;
			Child.ChildTask = NewObject<UBTTask_Wait>(Tree);
			Tree->RootNode->Children.Add(Child);
			AI->RunBTAsset = Tree;
		}
		Descent->InitializeHanging();
		Player = World->SpawnActor<AMetropiaCharacter>(FVector(1000.f, 0.f, 100.f), FRotator::ZeroRotator);
		APlayerController* PC = World->SpawnActor<APlayerController>();
		PC->SetPlayerState(World->SpawnActor<APlayerState>());
		PC->Possess(Player);
	}

	UMaterialInstanceDynamic* AttachFadeMaterial(float OriginalOpacity = 1.f)
	{
		// 스켈레탈 메시가 없는 테스트 캐릭터는 머티리얼 슬롯 수가 0이므로 실제 거미 메시를 연결한다.
		Spider->GetMesh()->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Assets/Enemy/ms02_03_Spider/Mesh/SKM_ms02_03_Spider.SKM_ms02_03_Spider")));
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Assets/Enemy/ms02_03_Spider/Materials/M_ms02_03_Spider_1.M_ms02_03_Spider_1"));
		UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Material, Spider);
		Instance->SetScalarParameterValue(TEXT("Opacity"), OriginalOpacity);
		Instance->SetScalarParameterValue(TEXT("DissolveAmount"), 0.35f);
		Spider->GetMesh()->SetMaterial(0, Instance);
		Descent->InitializeFadeMaterials();
		return Instance;
	}

	static float Opacity(UMaterialInstanceDynamic* Instance)
	{
		return Instance->K2_GetScalarParameterValue(TEXT("Opacity"));
	}

	static void AddKey(UBehaviorTree* Tree, FName Name, UBlackboardKeyType* Type)
	{
		FBlackboardEntry Entry;
		Entry.EntryName = Name;
		Entry.KeyType = Type;
		Tree->BlackboardAsset->Keys.Add(Entry);
	}

	void AddBlock(FVector Location, FVector Extent)
	{
		AActor* Block = World->SpawnActor<AActor>(Location, FRotator::ZeroRotator);
		UBoxComponent* Box = NewObject<UBoxComponent>(Block);
		Block->SetRootComponent(Box);
		Box->SetBoxExtent(Extent);
		Box->SetCollisionObjectType(ECC_WorldStatic);
		Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Box->SetCollisionResponseToAllChannels(ECR_Block);
		Box->RegisterComponent();
		Block->SetActorLocation(Location);
	}

	void Advance(float Duration)
	{
		while (Duration > 0.001f)
		{
			const float Step = FMath::Min(Duration, 0.05f);
			World->Tick(LEVELTICK_TimeOnly, Step);
			Descent->TickComponent(Step, LEVELTICK_All, nullptr);
			Duration -= Step;
		}
	}

	~FWorld()
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderDescentSequenceTest,
	"Metropia.Enemy.SpiderDescent.TriggerWaitDescentRotationLandingThenExistingAI",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderDescentSequenceTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	if (!TestNotNull(TEXT("Spider AI exists"), Fixture.AI)) return false;
	TestEqual(TEXT("Initially suspended"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Hanging);
	TestEqual(TEXT("Ceiling disables gravity movement"), Fixture.Spider->GetCharacterMovement()->MovementMode, MOVE_None);
	TestEqual(TEXT("Hanging retains hit query collision"), Fixture.Spider->GetCapsuleComponent()->GetCollisionEnabled(), ECollisionEnabled::QueryOnly);
	const FVector Anchor = Fixture.Cable->GetComponentLocation();
	Fixture.Spider->ActivateSpider(Fixture.Player);
	TestEqual(TEXT("Existing activation delay is honored"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Waiting);
	Fixture.Advance(0.5f);
	TestTrue(TEXT("No early movement"), Fixture.Spider->GetActorLocation().Equals(FVector(0.f, 0.f, 600.f), 0.1f));
	Fixture.Advance(3.f);
	TestEqual(TEXT("Descent is gradual"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Descending);
	TestTrue(TEXT("Midpoint lies between ceiling and floor"), Fixture.Spider->GetActorLocation().Z < 500.f && Fixture.Spider->GetActorLocation().Z > 150.f);
	TestTrue(TEXT("Anchor stays on ceiling"), Fixture.Cable->GetComponentLocation().Equals(Anchor, 0.1f));
	TestTrue(TEXT("End attaches to actual instance mesh"), Fixture.Cable->GetAttachedComponent() == Fixture.Spider->GetMesh());
	TestTrue(TEXT("AI remains blocked until landing"), Fixture.Spider->IsChaseBlocked());
	const FVector BeforeDuplicate = Fixture.Spider->GetActorLocation();
	Fixture.Spider->ActivateSpider(Fixture.Player);
	Fixture.Advance(0.1f);
	TestTrue(TEXT("Duplicate does not reset descent"), Fixture.Spider->GetActorLocation().Z < BeforeDuplicate.Z);
	Fixture.Advance(3.f);
	TestEqual(TEXT("Rotation starts after descent completes"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating);
	TestTrue(TEXT("Rotation still blocks chase"), Fixture.Spider->IsChaseBlocked());
	TestTrue(TEXT("Silk stays attached throughout rotation"), Fixture.Cable->GetAttachedComponent() == Fixture.Spider->GetMesh());
	Fixture.Advance(1.1f);
	TestEqual(TEXT("Landing pause follows rotation"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Landing);
	TestTrue(TEXT("Still blocks chase while landing"), Fixture.Spider->IsChaseBlocked());
	Fixture.Advance(0.5f);
	TestEqual(TEXT("Descent finishes"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Finished);
	TestFalse(TEXT("Existing chase guard released"), Fixture.Spider->IsChaseBlocked());
	TestEqual(TEXT("Existing spider AI enters Chase"), Fixture.Spider->GetState(), EEnemyState::Chase);
	if (!TestNotNull(TEXT("Blackboard exists after landing"), Fixture.AI->GetBlackboardComponent())) return false;
	TestTrue(TEXT("Existing blackboard receives player"), Fixture.AI->GetBlackboardComponent()->GetValueAsObject(Fixture.AI->GetPlayerKeyName()) == Fixture.Player);
	TestEqual(TEXT("Walking restored"), Fixture.Spider->GetCharacterMovement()->MovementMode, MOVE_Walking);
	TestTrue(TEXT("Original mesh offset restored"), Fixture.Spider->GetMesh()->GetRelativeLocation().Equals(FVector(0.f, 0.f, -90.f), 0.1f));
	Fixture.Advance(0.9f);
	TestFalse(TEXT("Silk retracts after release"), Fixture.Cable->IsVisible());
	TestFalse(TEXT("Cable simulation stops"), Fixture.Cable->IsComponentTickEnabled());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderDescentFloorTest,
	"Metropia.Enemy.SpiderDescent.MissingFloorDoesNotActivateAI",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderDescentFloorTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture(false);
	Fixture.Spider->ActivateSpider(Fixture.Player);
	Fixture.Advance(8.f);
	TestEqual(TEXT("No floor preserves hanging"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Hanging);
	TestTrue(TEXT("No floor does not activate AI"), Fixture.Spider->IsChaseBlocked());
	TestTrue(TEXT("No floor does not drop into void"), Fixture.Spider->GetActorLocation().Equals(FVector(0.f, 0.f, 600.f), 0.1f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderDescentObstructionTest,
	"Metropia.Enemy.SpiderDescent.BlockedDropPathDoesNotPassThroughGeometry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderDescentObstructionTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	// 중심선의 바닥 검사는 통과하지만 캡슐 옆면을 막는 장애물이다.
	Fixture.AddBlock(FVector(45.f, 0.f, 350.f), FVector(15.f, 100.f, 25.f));
	Fixture.Spider->ActivateSpider(Fixture.Player);
	TestEqual(TEXT("Blocked path stays hanging"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Hanging);
	TestTrue(TEXT("Blocked path does not activate AI"), Fixture.Spider->IsChaseBlocked());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderDescentCancelledTest,
	"Metropia.Enemy.SpiderDescent.DeathCancellationCannotWakeAI",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderDescentCancelledTest::RunTest(const FString& Parameters)
{
	for (const float CancelTime : {2.f, 6.8f, 7.8f})
	{
		MetropiaSpiderDescentTests::FWorld Fixture;
		Fixture.Spider->ActivateSpider(Fixture.Player);
		Fixture.Advance(CancelTime);
		const EMetropiaSpiderDescentPhase Expected = CancelTime < 6.5f ? EMetropiaSpiderDescentPhase::Descending :
			(CancelTime < 7.6f ? EMetropiaSpiderDescentPhase::Rotating : EMetropiaSpiderDescentPhase::Landing);
		TestEqual(TEXT("Cancel exercises descent, rotation and landing"), Fixture.Descent->GetPhase(), Expected);
		int32 CompletionCount = 0;
		Fixture.Descent->OnDescentFinished.AddLambda([&CompletionCount]() { ++CompletionCount; });
		// 사망 처리에서 사용하는 취소 경로만 검증하여 전리품과 래그돌은 실행하지 않는다.
		Fixture.Descent->CancelDescent();
		Fixture.Advance(8.f);
		TestEqual(TEXT("Cancellation persists"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Cancelled);
		TestEqual(TEXT("Cancelled sequence never completes"), CompletionCount, 0);
		TestTrue(TEXT("Cancelled sequence keeps AI blocked"), Fixture.Spider->IsChaseBlocked());
		TestFalse(TEXT("Cancelled silk is hidden"), Fixture.Cable->IsVisible());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderDescentLostTargetTest,
	"Metropia.Enemy.SpiderDescent.LostTargetLandsWithoutStartingAI",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderDescentLostTargetTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	Fixture.Spider->ActivateSpider(Fixture.Player);
	Fixture.Advance(2.f);
	Fixture.Player->Destroy();
	Fixture.Advance(6.5f);
	TestEqual(TEXT("Descent still finishes safely"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Finished);
	TestTrue(TEXT("Lost player does not start AI"), Fixture.Spider->IsChaseBlocked());
	TestEqual(TEXT("No chase state for lost target"), Fixture.Spider->GetState(), EEnemyState::Idle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderDescentLegacyTest,
	"Metropia.Enemy.SpiderDescent.GroundSpiderKeepsImmediateActivation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderDescentLegacyTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	Fixture.Descent->CancelDescent();
	Fixture.Descent->bUseCeilingDescent = false;
	Fixture.Spider->ActivateSpider(Fixture.Player);
	TestFalse(TEXT("Ground spider immediately releases chase guard"), Fixture.Spider->IsChaseBlocked());
	TestEqual(TEXT("Ground spider uses existing AI"), Fixture.Spider->GetState(), EEnemyState::Chase);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderDescentSpeedTest,
	"Metropia.Enemy.SpiderDescent.SpeedControlsLandingTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderDescentSpeedTest::RunTest(const FString& Parameters)
{
	for (const float Speed : {100.f, 200.f})
	{
		MetropiaSpiderDescentTests::FWorld Fixture;
		// 천장 대기 초기화 후 바꾼 속도도 다음 발동에 적용되어야 한다.
		Fixture.Descent->DescentSpeed = Speed;
		const float LandingZ = Fixture.Spider->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f;
		const float TravelTime = (600.f - LandingZ) / Speed;
		Fixture.Spider->ActivateSpider(Fixture.Player);
		Fixture.Advance(0.5f);
		TestTrue(TEXT("Speed does not skip trigger delay"), Fixture.Spider->GetActorLocation().Equals(FVector(0.f, 0.f, 600.f), 0.1f));
		Fixture.Advance(0.5f + TravelTime * 0.5f);
		TestEqual(TEXT("Halfway through descent"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Descending);
		TestTrue(TEXT("Speed reaches vertical midpoint on schedule"), FMath::IsNearlyEqual(Fixture.Spider->GetActorLocation().Z, (600.f + LandingZ) * 0.5f, 1.f));
		TestTrue(TEXT("AI blocked while descending"), Fixture.Spider->IsChaseBlocked());
		Fixture.Advance(TravelTime * 0.5f + 0.1f);
		TestEqual(TEXT("Selected speed determines descent completion time"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating);
		TestTrue(TEXT("Descent ends at floor height"), FMath::IsNearlyEqual(Fixture.Spider->GetActorLocation().Z, LandingZ, 0.1f));
		Fixture.Advance(1.1f);
		TestEqual(TEXT("Rotation duration is independent of descent speed"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Landing);
		Fixture.Advance(0.4f);
		TestEqual(TEXT("Speed still preserves landing pause and completion"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Finished);
		TestFalse(TEXT("AI resumes after speed-controlled descent"), Fixture.Spider->IsChaseBlocked());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderDescentDurationFallbackTest,
	"Metropia.Enemy.SpiderDescent.ZeroSpeedUsesDurationSetBeforeTrigger",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderDescentDurationFallbackTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	Fixture.Descent->DescentSpeed = 0.f;
	Fixture.Descent->DescentDuration = 3.f;
	Fixture.Spider->ActivateSpider(Fixture.Player);
	Fixture.Advance(3.f);
	TestEqual(TEXT("Duration fallback keeps descent in progress"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Descending);
	Fixture.Advance(1.1f);
	TestEqual(TEXT("Duration edited while hanging controls descent completion"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderDescentFlipSpeedTest,
	"Metropia.Enemy.SpiderDescent.FlipSpeedControlsIndependentRotationAfterDescent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderDescentFlipSpeedTest::RunTest(const FString& Parameters)
{
	for (const float DescentDuration : {4.f, 8.f})
	{
		for (const float Speed : {0.5f, 1.f, 2.f})
		{
			MetropiaSpiderDescentTests::FWorld Fixture;
			Fixture.Descent->DescentDuration = DescentDuration;
			Fixture.Descent->FlipSpeedMultiplier = Speed;
			const FQuat OriginalRotation = FRotator(0.f, -90.f, 0.f).Quaternion();
			Fixture.Spider->ActivateSpider(Fixture.Player);
			// 발동 시 설정을 유지하여 도중 변경으로 회전 시간이 달라지지 않는지 확인한다.
			Fixture.Descent->FlipSpeedMultiplier = 4.f;
			Fixture.Descent->FlipDuration = 0.01f;
			const float RotationDuration = 1.1f / Speed;
			Fixture.Advance(1.f + DescentDuration - 0.2f);
			TestEqual(TEXT("No rotation phase before descent ends"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Descending);
			const float HangingAngle = FMath::RadiansToDegrees(Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().AngularDistance(OriginalRotation));
			TestTrue(TEXT("Keeps hanging orientation during descent within sway range"), FMath::IsNearlyEqual(HangingAngle, 180.f, 5.1f));
			TestTrue(TEXT("Keeps hanging mesh offset during descent"), Fixture.Spider->GetMesh()->GetRelativeLocation().Equals(FVector(0.f, 0.f, 90.f), 0.1f));
			Fixture.Advance(0.3f);
			TestEqual(TEXT("Rotation starts only after descent ends"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating);
			const FVector RotationLocation = Fixture.Spider->GetActorLocation();
			Fixture.Spider->ActivateSpider(Fixture.Player);
			Fixture.Advance(RotationDuration * 0.5f - 0.1f);
			const float HalfAngle = FMath::RadiansToDegrees(Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().AngularDistance(OriginalRotation));
			TestTrue(TEXT("Independent flip speed reaches half rotation on schedule"), FMath::IsNearlyEqual(HalfAngle, 90.f, 1.f));
			TestTrue(TEXT("Actor stays fixed during rotation"), Fixture.Spider->GetActorLocation().Equals(RotationLocation, 0.1f));
			TestTrue(TEXT("Mesh offset blends continuously through rotation"), FMath::IsNearlyZero(Fixture.Spider->GetMesh()->GetRelativeLocation().Z, 0.1f));
			TestTrue(TEXT("Rotation preserves chase block"), Fixture.Spider->IsChaseBlocked());
			TestEqual(TEXT("Movement remains disabled while rotating"), Fixture.Spider->GetCharacterMovement()->MovementMode, MOVE_None);
			TestTrue(TEXT("Cable remains visible while rotating"), Fixture.Cable->IsVisible());
			TestTrue(TEXT("Cable remains attached while rotating"), Fixture.Cable->GetAttachedComponent() == Fixture.Spider->GetMesh());
			Fixture.Advance(RotationDuration * 0.5f + 0.1f);
			TestEqual(TEXT("Landing pause begins after full rotation"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Landing);
			TestTrue(TEXT("Fully upright after rotation for every speed"), Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().Equals(OriginalRotation, 0.001f));
			TestTrue(TEXT("Original mesh offset after rotation"), Fixture.Spider->GetMesh()->GetRelativeLocation().Equals(FVector(0.f, 0.f, -90.f), 0.1f));
			TestTrue(TEXT("Actor stays fixed during landing pause"), Fixture.Spider->GetActorLocation().Equals(RotationLocation, 0.1f));
			Fixture.Advance(0.4f);
			TestFalse(TEXT("AI resumes after rotation and landing pause"), Fixture.Spider->IsChaseBlocked());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderDescentFlipSpeedClampTest,
	"Metropia.Enemy.SpiderDescent.InvalidFlipSpeedStillFinishesUpright",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderDescentFlipSpeedClampTest::RunTest(const FString& Parameters)
{
	for (const float Speed : {0.f, -1.f})
	{
		MetropiaSpiderDescentTests::FWorld Fixture;
		Fixture.Descent->DescentDuration = 5.f;
		Fixture.Descent->FlipSpeedMultiplier = Speed;
		Fixture.Spider->ActivateSpider(Fixture.Player);
		Fixture.Advance(8.75f);
		TestEqual(TEXT("Invalid speed clamps to slow independent rotation"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating);
		const FQuat OriginalRotation = FRotator(0.f, -90.f, 0.f).Quaternion();
		const float HalfAngle = FMath::RadiansToDegrees(Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().AngularDistance(OriginalRotation));
		TestTrue(TEXT("Clamped speed reaches independent rotation midpoint"), FMath::IsNearlyEqual(HalfAngle, 90.f, 1.f));
		Fixture.Advance(2.85f);
		TestEqual(TEXT("Invalid speed does not prevent landing"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Landing);
		TestTrue(TEXT("Invalid speed still restores upright pose"), Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().Equals(OriginalRotation, 0.001f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderRotationDurationTest,
	"Metropia.Enemy.SpiderDescent.FlipDurationCanBeConfiguredBeforeTrigger",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderRotationDurationTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	Fixture.Descent->DescentDuration = 2.f;
	Fixture.Descent->FlipDuration = 2.f;
	Fixture.Descent->FlipSpeedMultiplier = 2.f;
	Fixture.Spider->ActivateSpider(Fixture.Player);
	Fixture.Advance(3.5f);
	TestEqual(TEXT("Custom base duration reaches rotation stage"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating);
	const float Angle = FMath::RadiansToDegrees(Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().AngularDistance(FRotator(0.f, -90.f, 0.f).Quaternion()));
	TestTrue(TEXT("Base duration and multiplier define independent midpoint"), FMath::IsNearlyEqual(Angle, 90.f, 1.f));
	Fixture.Advance(0.6f);
	TestEqual(TEXT("Custom rotation ends before landing pause"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Landing);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderRotationReplicationTest,
	"Metropia.Enemy.SpiderDescent.ReplicatedRotationStateReconstructsElapsedPose",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderRotationReplicationTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	FStructProperty* Property = FindFProperty<FStructProperty>(UMetropiaSpiderDescentComponent::StaticClass(), TEXT("DescentState"));
	if (!TestNotNull(TEXT("Replicated state exists"), Property)) return false;
	FMetropiaSpiderDescentState* State = Property->ContainerPtrToValuePtr<FMetropiaSpiderDescentState>(Fixture.Descent);
	State->Phase = EMetropiaSpiderDescentPhase::Rotating;
	State->HangingRotationAngles = FVector(0.f, 0.f, -180.f);
	State->WaitDuration = 1.f;
	State->Duration = 5.f;
	State->FlipDuration = 2.f;
	State->StartServerTime = Fixture.World->GetTimeSeconds() - 7.f;
	// 복제된 상태가 회전 도중 도착했을 때 알림 함수가 현재 자세를 복원하는지 검증한다.
	UFunction* Notification = Fixture.Descent->FindFunctionChecked(TEXT("OnRep_DescentState"));
	Fixture.Descent->ProcessEvent(Notification, nullptr);
	const FQuat OriginalRotation = FRotator(0.f, -90.f, 0.f).Quaternion();
	const float Angle = FMath::RadiansToDegrees(Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().AngularDistance(OriginalRotation));
	TestTrue(TEXT("Replicated rotation reconstructs elapsed midpoint"), FMath::IsNearlyEqual(Angle, 90.f, 1.f));
	const FVector LocalUp = (Fixture.Spider->GetActorQuat() * OriginalRotation).UnrotateVector(Fixture.Spider->GetMesh()->GetUpVector());
	TestTrue(TEXT("Replicated placement controls signed rotation direction"), LocalUp.Y < -0.99f);
	TestTrue(TEXT("Replicated rotation remains suspended"), Fixture.Descent->IsSuspended());
	TestTrue(TEXT("Replicated rotation retains cable attachment"), Fixture.Cable->GetAttachedComponent() == Fixture.Spider->GetMesh());
	State->Phase = EMetropiaSpiderDescentPhase::Landing;
	Fixture.Descent->ProcessEvent(Notification, nullptr);
	TestTrue(TEXT("Replicated landing restores upright pose"), Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().Equals(OriginalRotation, 0.001f));
	TestEqual(TEXT("Replicated landing still pauses movement"), Fixture.Spider->GetCharacterMovement()->MovementMode, MOVE_None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderRotationLargeTickTest,
	"Metropia.Enemy.SpiderDescent.LongFrameCompletesSequenceOnlyOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderRotationLargeTickTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	int32 CompletionCount = 0;
	Fixture.Descent->OnDescentFinished.AddLambda([&CompletionCount]() { ++CompletionCount; });
	Fixture.Spider->ActivateSpider(Fixture.Player);
	// 엔진의 프레임 시간 상한을 반영해 서버 시각만 진행하고 컴포넌트 틱은 한 번에 처리한다.
	for (int32 Frame = 0; Frame < 200; ++Frame)
	{
		Fixture.World->Tick(LEVELTICK_TimeOnly, 0.05f);
	}
	TestEqual(TEXT("No component tick leaves sequence waiting"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Waiting);
	Fixture.Descent->TickComponent(10.f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Long frame progresses through all stages"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Finished);
	Fixture.Descent->TickComponent(0.1f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Completion fires only once"), CompletionCount, 1);
	TestFalse(TEXT("Long frame still activates existing AI"), Fixture.Spider->IsChaseBlocked());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderRotationDirectionContinuityTest,
	"Metropia.Enemy.SpiderDescent.RotationDirectionStaysContinuousAtSigned180Degrees",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderRotationDirectionContinuityTest::RunTest(const FString& Parameters)
{
	for (const float Angle : {180.f, -180.f})
	{
		for (const float PlacedYaw : {0.f, 45.f, 135.f})
		{
			MetropiaSpiderDescentTests::FWorld Fixture(true, FRotator(0.f, 0.f, Angle), FRotator(0.f, PlacedYaw, 0.f));
			Fixture.Descent->DescentDuration = 1.f;
			// 180도 경계에서 방향이 여러 번 바뀌던 느린 회전 조건으로 매 프레임 연속성을 검사한다.
			Fixture.Descent->FlipDuration = 6.f;
			Fixture.Spider->ActivateSpider(Fixture.Player);
			Fixture.Advance(2.05f);
			if (!TestEqual(TEXT("Continuity samples begin in rotation"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating)) return false;
			const FQuat OriginalRotation = FRotator(0.f, -90.f, 0.f).Quaternion();
			FQuat Previous = Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion();
			double PreviousDistance = Previous.AngularDistance(OriginalRotation);
			for (int32 Frame = 0; Frame < 360; ++Frame)
			{
				Fixture.Advance(1.f / 60.f);
				const FQuat Current = Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion();
				const double StepDegrees = FMath::RadiansToDegrees(Previous.AngularDistance(Current));
				if (!TestTrue(FString::Printf(TEXT("No direction jump (roll %.0f, yaw %.0f, frame %d, step %.3f)"), Angle, PlacedYaw, Frame, StepDegrees), StepDegrees < 2.f)) return false;
				const double Distance = Current.AngularDistance(OriginalRotation);
				if (!TestTrue(TEXT("Rotation steadily approaches upright pose"), Distance <= PreviousDistance + 0.0001)) return false;
				if (Fixture.Descent->GetPhase() == EMetropiaSpiderDescentPhase::Rotating)
				{
					const FVector LocalUp = (Fixture.Spider->GetActorQuat() * OriginalRotation).UnrotateVector(Fixture.Spider->GetMesh()->GetUpVector());
					if (!TestTrue(TEXT("Placed sign and facing stay on the selected side"), LocalUp.Y * FMath::Sign(Angle) >= -0.0001)) return false;
				}
				Previous = Current;
				PreviousDistance = Distance;
			}
			TestEqual(TEXT("Continuous rotation ends in landing pause"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Landing);
			TestTrue(TEXT("Placed actor facing remains fixed"), Fixture.Spider->GetActorRotation().Equals(FRotator(0.f, PlacedYaw, 0.f), 0.01f));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderRotationPlacementSnapshotTest,
	"Metropia.Enemy.SpiderDescent.RotationUsesFixedPlacedStartPose",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderRotationPlacementSnapshotTest::RunTest(const FString& Parameters)
{
	const FRotator PlacedHangingRotation(10.f, 20.f, 180.f);
	MetropiaSpiderDescentTests::FWorld Fixture(true, PlacedHangingRotation, FRotator(0.f, 72.f, 0.f));
	const FQuat OriginalRotation = FRotator(0.f, -90.f, 0.f).Quaternion();
	TestTrue(TEXT("Hanging pose matches initial placement"), Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().Equals(OriginalRotation * PlacedHangingRotation.Quaternion(), 0.001f));
	Fixture.Descent->DescentDuration = 1.f;
	Fixture.Descent->FlipDuration = 6.f;
	Fixture.Spider->ActivateSpider(Fixture.Player);
	Fixture.Advance(4.f);
	TestEqual(TEXT("Placement snapshot checked during rotation"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating);
	const FQuat Before = Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion();
	// 회전 도중 설정이 바뀌어도 이미 시작한 경로와 자세를 다시 선택하지 않는다.
	Fixture.Descent->HangingRotation = FRotator(-40.f, 130.f, -180.f);
	Fixture.Descent->TickComponent(0.f, LEVELTICK_All, nullptr);
	TestTrue(TEXT("Start pose remains fixed after runtime setting change"), Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().Equals(Before, 0.001f));
	Fixture.Advance(4.1f);
	TestEqual(TEXT("Configured multi-axis pose still ends in landing"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Landing);
	TestTrue(TEXT("Multi-axis placement fully restores upright pose"), Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().Equals(OriginalRotation, 0.001f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderRotationAngleSerializationTest,
	"Metropia.Enemy.SpiderDescent.PlacedAngleSerializationPreservesSignedRotation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderRotationAngleSerializationTest::RunTest(const FString& Parameters)
{
	for (const double Roll : {180.0, -180.0})
	{
		FVector PlacedAngles(10.0, -20.0, Roll);
		FBitWriter Writer(256, true);
		// FVector는 오류가 없으면 성공 상태를 변경하지 않으므로 호출자가 성공으로 초기화한다.
		bool bSuccess = true;
		PlacedAngles.NetSerialize(Writer, nullptr, bSuccess);
		TestTrue(TEXT("Placed angle network serialization succeeds"), bSuccess && !Writer.IsError());
		FVector ReceivedAngles;
		FBitReader Reader(Writer.GetData(), Writer.GetNumBits());
		ReceivedAngles.NetSerialize(Reader, nullptr, bSuccess);
		TestTrue(TEXT("Placed angle network deserialization succeeds"), bSuccess && !Reader.IsError());
		TestTrue(TEXT("All signed placement angles survive network compression"), ReceivedAngles.Equals(PlacedAngles, 0.0001));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderFadeCurveRangeTest,
	"Metropia.Enemy.SpiderDescent.Fade.CurveRangeUsesExistingDeathMaterial",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderFadeCurveRangeTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	Fixture.Descent->DescentDuration = 4.f;
	Fixture.Descent->FadeProgressRange = FVector2D(0.25f, 0.75f);
	FRichCurve* Curve = Fixture.Descent->FadeCurve.GetRichCurve();
	Curve->Reset(); Curve->AddKey(0.f, 0.f); Curve->AddKey(0.5f, 0.2f); Curve->AddKey(1.f, 1.f);
	UMaterialInstanceDynamic* MID = Fixture.AttachFadeMaterial();
	TestEqual(TEXT("Initially invisible"), Fixture.Opacity(MID), 0.f);
	TestTrue(TEXT("Reuses the existing death MID"), Fixture.Spider->GetMesh()->GetMaterial(0) == MID);
	Fixture.Spider->ActivateSpider(Fixture.Player);
	// 발동 후 설정 편집은 현재 진행 중인 페이드의 복제된 커브를 변경하지 않는다.
	Curve->Reset(); Curve->AddKey(0.f, 0.9f); Curve->AddKey(1.f, 0.9f);
	Fixture.Descent->FadeProgressRange = FVector2D(0.f, 1.f);
	Fixture.Advance(1.8f);
	TestEqual(TEXT("Invisible until range begins"), Fixture.Opacity(MID), 0.f);
	Fixture.Advance(1.2f);
	TestTrue(TEXT("Normalized range evaluates configured non-linear curve"), FMath::IsNearlyEqual(Fixture.Opacity(MID), 0.2f, 0.001f));
	TestTrue(TEXT("Fade does not alter dissolve parameter"), FMath::IsNearlyEqual(MID->K2_GetScalarParameterValue(TEXT("DissolveAmount")), 0.35f));
	Fixture.Advance(1.f);
	TestEqual(TEXT("Fully visible when fade range ends"), Fixture.Opacity(MID), 1.f);
	Fixture.Advance(1.1f);
	TestEqual(TEXT("Fully visible throughout rotation"), Fixture.Opacity(MID), 1.f);
	Fixture.Advance(1.5f);
	TestEqual(TEXT("Fade preserves sequence completion"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Finished);
	TestEqual(TEXT("Remains fully visible during chase"), Fixture.Opacity(MID), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderFadeDisabledTest,
	"Metropia.Enemy.SpiderDescent.Fade.DisabledDoesNotChangeOpacity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderFadeDisabledTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	Fixture.Descent->bUseDescentFade = false;
	Fixture.Descent->DescentDuration = 1.f;
	UMaterialInstanceDynamic* MID = Fixture.AttachFadeMaterial(0.63f);
	TestTrue(TEXT("Disabled fade preserves initial opacity"), FMath::IsNearlyEqual(Fixture.Opacity(MID), 0.63f));
	Fixture.Spider->ActivateSpider(Fixture.Player);
	Fixture.Advance(4.f);
	TestTrue(TEXT("Disabled fade preserves opacity after sequence"), FMath::IsNearlyEqual(Fixture.Opacity(MID), 0.63f));
	TestFalse(TEXT("Disabled fade does not block chase"), Fixture.Spider->IsChaseBlocked());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderFadeRuntimeDisableTest,
	"Metropia.Enemy.SpiderDescent.Fade.DisableDuringDescentRestoresOriginalOpacity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderFadeRuntimeDisableTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	Fixture.Descent->DescentDuration = 4.f;
	UMaterialInstanceDynamic* MID = Fixture.AttachFadeMaterial(0.7f);
	Fixture.Spider->ActivateSpider(Fixture.Player);
	Fixture.Advance(3.f);
	TestTrue(TEXT("Linear default fades through midpoint"), FMath::IsNearlyEqual(Fixture.Opacity(MID), 0.5f, 0.001f));
	Fixture.Descent->bUseDescentFade = false;
	Fixture.Advance(0.1f);
	TestTrue(TEXT("Runtime disable restores captured opacity"), FMath::IsNearlyEqual(Fixture.Opacity(MID), 0.7f));
	Fixture.Advance(4.f);
	TestTrue(TEXT("Disabled fade stops overwriting opacity"), FMath::IsNearlyEqual(Fixture.Opacity(MID), 0.7f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderFadeFallbackTest,
	"Metropia.Enemy.SpiderDescent.Fade.InvalidRangeEmptyCurveAndOvershootAreHandled",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderFadeFallbackTest::RunTest(const FString& Parameters)
{
	for (const bool bOvershoot : {false, true})
	{
		MetropiaSpiderDescentTests::FWorld Fixture;
		Fixture.Descent->DescentDuration = 4.f;
		Fixture.Descent->FadeProgressRange = FVector2D(0.8f, 0.2f);
		FRichCurve* Curve = Fixture.Descent->FadeCurve.GetRichCurve();
		Curve->Reset();
		if (bOvershoot) { Curve->AddKey(0.f, 0.f); Curve->AddKey(0.5f, 1.7f); Curve->AddKey(1.f, 1.f); }
		UMaterialInstanceDynamic* MID = Fixture.AttachFadeMaterial();
		Fixture.Spider->ActivateSpider(Fixture.Player);
		Fixture.Advance(3.f);
		TestTrue(TEXT("Invalid range defaults to whole descent and curve output clamps"), FMath::IsNearlyEqual(Fixture.Opacity(MID), bOvershoot ? 1.f : 0.5f, 0.001f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderFadeCancelTest,
	"Metropia.Enemy.SpiderDescent.Fade.CancellationRestoresOpacityWithoutBreakingDissolve",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderFadeCancelTest::RunTest(const FString& Parameters)
{
	for (const float CancelTime : {0.5f, 2.5f, 6.8f, 7.8f})
	{
		MetropiaSpiderDescentTests::FWorld Fixture;
		UMaterialInstanceDynamic* MID = Fixture.AttachFadeMaterial(0.7f);
		Fixture.Spider->ActivateSpider(Fixture.Player);
		Fixture.Advance(CancelTime);
		Fixture.Descent->CancelDescent();
		TestTrue(TEXT("Cancellation restores opacity in every phase"), FMath::IsNearlyEqual(Fixture.Opacity(MID), 0.7f));
		MID->SetScalarParameterValue(TEXT("DissolveAmount"), 0.9f);
		Fixture.Advance(8.f);
		TestTrue(TEXT("Cancellation leaves original MID and death parameter available"), Fixture.Spider->GetMesh()->GetMaterial(0) == MID && FMath::IsNearlyEqual(MID->K2_GetScalarParameterValue(TEXT("DissolveAmount")), 0.9f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderFadeReplicationTest,
	"Metropia.Enemy.SpiderDescent.Fade.ReplicatedCurveReconstructsLateDescentOpacity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderFadeReplicationTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	UMaterialInstanceDynamic* MID = Fixture.AttachFadeMaterial();
	FStructProperty* Property = FindFProperty<FStructProperty>(UMetropiaSpiderDescentComponent::StaticClass(), TEXT("DescentState"));
	if (!TestNotNull(TEXT("Replicated descent state exists"), Property)) return false;
	FMetropiaSpiderDescentState* State = Property->ContainerPtrToValuePtr<FMetropiaSpiderDescentState>(Fixture.Descent);
	State->Phase = EMetropiaSpiderDescentPhase::Descending;
	State->StartServerTime = Fixture.World->GetTimeSeconds() - 3.f;
	State->WaitDuration = 1.f; State->Duration = 4.f;
	State->bUseDescentFade = true;
	State->FadeProgressRange = FVector2D(0.25f, 0.75f);
	State->FadeCurve.Reset(); State->FadeCurve.AddKey(0.f, 0.f); State->FadeCurve.AddKey(0.5f, 0.3f); State->FadeCurve.AddKey(1.f, 1.f);
	Fixture.Descent->ProcessEvent(Fixture.Descent->FindFunctionChecked(TEXT("OnRep_DescentState")), nullptr);
	TestTrue(TEXT("Late replicated state uses curve and server time"), FMath::IsNearlyEqual(Fixture.Opacity(MID), 0.3f, 0.001f));
	State->Phase = EMetropiaSpiderDescentPhase::Rotating;
	Fixture.Descent->ProcessEvent(Fixture.Descent->FindFunctionChecked(TEXT("OnRep_DescentState")), nullptr);
	TestEqual(TEXT("Replicated rotation forces full visibility"), Fixture.Opacity(MID), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderMovementCurveDefaultTest,
	"Metropia.Enemy.SpiderDescent.MovementCurve.DefaultAndEmptyPreserveSmoothDescent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderMovementCurveDefaultTest::RunTest(const FString& Parameters)
{
	for (const bool bEmpty : {false, true})
	{
		MetropiaSpiderDescentTests::FWorld Fixture;
		Fixture.Descent->DescentDuration = 4.f;
		Fixture.Descent->SwayAmplitude = 0.f;
		if (bEmpty) Fixture.Descent->DescentCurve.GetRichCurve()->Reset();
		TestTrue(TEXT("Descent starts"), Fixture.Descent->StartDescent(0.f));
		const float LandingZ = Fixture.Spider->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f;
		Fixture.Advance(1.f);
		TestTrue(TEXT("Quarter time preserves original smooth step"), FMath::IsNearlyEqual(Fixture.Spider->GetActorLocation().Z, FMath::Lerp(600.f, LandingZ, 0.15625f), 0.1f));
		Fixture.Advance(2.f);
		TestTrue(TEXT("Three quarter time preserves original smooth step"), FMath::IsNearlyEqual(Fixture.Spider->GetActorLocation().Z, FMath::Lerp(600.f, LandingZ, 0.84375f), 0.1f));
		Fixture.Advance(1.05f);
		TestEqual(TEXT("Completion enters separate rotation"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating);
		TestTrue(TEXT("Exact landing position"), FMath::IsNearlyEqual(Fixture.Spider->GetActorLocation().Z, LandingZ, 0.1f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderMovementCurveSnapshotTest,
	"Metropia.Enemy.SpiderDescent.MovementCurve.InlineAndExternalSnapshotsKeepFadeIndependent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderMovementCurveSnapshotTest::RunTest(const FString& Parameters)
{
	for (const bool bExternal : {false, true})
	{
		MetropiaSpiderDescentTests::FWorld Fixture;
		Fixture.Descent->DescentDuration = 4.f;
		Fixture.Descent->SwayAmplitude = 0.f;
		UMaterialInstanceDynamic* MID = Fixture.AttachFadeMaterial();
		if (bExternal) Fixture.Descent->DescentCurve.ExternalCurve = NewObject<UCurveFloat>(Fixture.Descent);
		FRichCurve* Curve = Fixture.Descent->DescentCurve.GetRichCurve();
		Curve->Reset(); Curve->AddKey(0.f, 0.f); Curve->AddKey(0.5f, 0.2f); Curve->AddKey(1.f, 1.f);
		TestTrue(TEXT("Custom descent starts"), Fixture.Descent->StartDescent(0.f));
		// 발동 후 수정해도 발동 시 고정한 커브로 계속 이동하는지 확인한다.
		Curve->Reset(); Curve->AddKey(0.f, 0.9f); Curve->AddKey(1.f, 0.9f);
		const float LandingZ = Fixture.Spider->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f;
		Fixture.Advance(2.f);
		TestTrue(TEXT("Half time uses snapshot custom position"), FMath::IsNearlyEqual(Fixture.Spider->GetActorLocation().Z, FMath::Lerp(600.f, LandingZ, 0.2f), 0.1f));
		TestTrue(TEXT("Fade still follows time rather than custom position"), FMath::IsNearlyEqual(Fixture.Opacity(MID), 0.5f, 0.001f));
		TestEqual(TEXT("Custom curve does not finish early"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Descending);
		Fixture.Advance(2.05f);
		TestEqual(TEXT("Configured duration still controls rotation start"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating);
		TestTrue(TEXT("Custom curve lands exactly"), FMath::IsNearlyEqual(Fixture.Spider->GetActorLocation().Z, LandingZ, 0.1f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderMovementCurveBoundsTest,
	"Metropia.Enemy.SpiderDescent.MovementCurve.BoundsNonFiniteAndEndpointsAreSafe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderMovementCurveBoundsTest::RunTest(const FString& Parameters)
{
	for (const float Value : {-0.5f, 1.5f, std::numeric_limits<float>::quiet_NaN()})
	{
		MetropiaSpiderDescentTests::FWorld Fixture;
		Fixture.Descent->DescentDuration = 4.f;
		Fixture.Descent->SwayAmplitude = 0.f;
		FRichCurve* Curve = Fixture.Descent->DescentCurve.GetRichCurve();
		Curve->Reset(); Curve->AddKey(0.f, Value); Curve->AddKey(1.f, Value);
		TestTrue(TEXT("Invalid output curve still starts"), Fixture.Descent->StartDescent(0.f));
		Fixture.Descent->TickComponent(0.f, LEVELTICK_All, nullptr);
		TestTrue(TEXT("Start position ignores arbitrary first key"), FMath::IsNearlyEqual(Fixture.Spider->GetActorLocation().Z, 600.f, 0.1f));
		Fixture.Advance(1.f);
		const float LandingZ = Fixture.Spider->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f;
		const float Expected = FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.f, 1.f) : 0.15625f;
		TestTrue(TEXT("Invalid output is clamped or falls back to smooth step"), FMath::IsNearlyEqual(Fixture.Spider->GetActorLocation().Z, FMath::Lerp(600.f, LandingZ, Expected), 0.1f));
		TestEqual(TEXT("Reaching floor early does not skip timed descent"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Descending);
		Fixture.Advance(3.05f);
		TestTrue(TEXT("Endpoint is exact despite arbitrary final key"), FMath::IsNearlyEqual(Fixture.Spider->GetActorLocation().Z, LandingZ, 0.1f));
		TestEqual(TEXT("Invalid output does not prevent rotation"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Rotating);
	}
	return true;
}

namespace MetropiaSpiderDescentTests
{
// FTimerManager는 같은 프레임에 두 번 틱하지 않으므로 프레임 번호를 올려 가며 진행한다.
static void AdvanceTimers(UWorld* World, float Seconds)
{
	++GFrameCounter;
	World->GetTimerManager().Tick(Seconds);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderHangingIdleTickTest,
	"Metropia.Enemy.SpiderDescent.HangingIdle.DescentTickOffAndCableStopsAfterSettleTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderHangingIdleTickTest::RunTest(const FString& Parameters)
{
	{
	MetropiaSpiderDescentTests::FWorld Fixture;
	TestEqual(TEXT("Spider is hanging"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Hanging);
	TestFalse(TEXT("Hanging does not tick the descent component"), Fixture.Descent->IsComponentTickEnabled());
	TestTrue(TEXT("Cable keeps simulating while it settles"), Fixture.Cable->IsComponentTickEnabled());
	TestTrue(TEXT("Cable is visible while hanging"), Fixture.Cable->IsVisible());
	const FQuat OriginalRotation = FRotator(0.f, -90.f, 0.f).Quaternion();
	TestTrue(TEXT("Hanging pose is applied once without ticking"),
		Fixture.Spider->GetMesh()->GetRelativeRotation().Quaternion().Equals(OriginalRotation * FRotator(0.f, 0.f, 180.f).Quaternion(), 0.001f));

	// 지연 등록된 타이머는 첫 틱에서 활성화되므로 작은 틱으로 먼저 시작 시점을 맞춘다.
	MetropiaSpiderDescentTests::AdvanceTimers(Fixture.World, 0.01f);
	MetropiaSpiderDescentTests::AdvanceTimers(Fixture.World, 0.9f);
	TestTrue(TEXT("Cable still ticks before the settle time"), Fixture.Cable->IsComponentTickEnabled());
	MetropiaSpiderDescentTests::AdvanceTimers(Fixture.World, 0.2f);
	TestFalse(TEXT("Cable tick stops after the settle time"), Fixture.Cable->IsComponentTickEnabled());
	TestFalse(TEXT("Descent component stays idle"), Fixture.Descent->IsComponentTickEnabled());
	TestTrue(TEXT("Settled cable stays visible"), Fixture.Cable->IsVisible());
	TestEqual(TEXT("Still hanging after the cable settled"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Hanging);

	// 관련성 재진입처럼 Hanging 상태가 다시 도착하면 자세를 다시 적용하고 거미줄을 한 번 더 안정시킨다.
	Fixture.Descent->ProcessEvent(Fixture.Descent->FindFunctionChecked(TEXT("OnRep_DescentState")), nullptr);
	TestTrue(TEXT("Re-received hanging state restarts cable settling"), Fixture.Cable->IsComponentTickEnabled());
	TestFalse(TEXT("Re-received hanging state keeps descent idle"), Fixture.Descent->IsComponentTickEnabled());
	MetropiaSpiderDescentTests::AdvanceTimers(Fixture.World, 0.01f);
	MetropiaSpiderDescentTests::AdvanceTimers(Fixture.World, 1.1f);
	TestFalse(TEXT("Cable settles again after re-entry"), Fixture.Cable->IsComponentTickEnabled());
	}

	// 설정 시간이 0이면 거미줄도 즉시 끈다.
	{
		MetropiaSpiderDescentTests::FWorld Instant;
		Instant.Descent->HangingCableSettleTime = 0.f;
		Instant.Descent->ProcessEvent(Instant.Descent->FindFunctionChecked(TEXT("OnRep_DescentState")), nullptr);
		TestFalse(TEXT("Zero settle time stops the cable immediately"), Instant.Cable->IsComponentTickEnabled());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderHangingIdleTriggerTest,
	"Metropia.Enemy.SpiderDescent.HangingIdle.TriggerBeforeSettleKeepsTicksAndLateTimerIsHarmless",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderHangingIdleTriggerTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	MetropiaSpiderDescentTests::AdvanceTimers(Fixture.World, 0.01f);
	MetropiaSpiderDescentTests::AdvanceTimers(Fixture.World, 0.5f);
	Fixture.Spider->ActivateSpider(Fixture.Player);
	TestTrue(TEXT("Trigger leaves hanging"), Fixture.Descent->GetPhase() != EMetropiaSpiderDescentPhase::Hanging);
	TestTrue(TEXT("Trigger enables descent tick"), Fixture.Descent->IsComponentTickEnabled());
	TestTrue(TEXT("Trigger keeps cable tick"), Fixture.Cable->IsComponentTickEnabled());
	// 취소하지 않으면 남은 유예 타이머가 하강 중 거미줄 틱을 꺼 버린다.
	MetropiaSpiderDescentTests::AdvanceTimers(Fixture.World, 2.f);
	TestTrue(TEXT("Late settle timer does not stop the descent tick"), Fixture.Descent->IsComponentTickEnabled());
	TestTrue(TEXT("Late settle timer does not stop the cable during descent"), Fixture.Cable->IsComponentTickEnabled());
	Fixture.Advance(9.f);
	TestEqual(TEXT("Descent still completes"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Finished);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderHangingIdleCancelTest,
	"Metropia.Enemy.SpiderDescent.HangingIdle.CancelDuringSettleStopsBothTicks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderHangingIdleCancelTest::RunTest(const FString& Parameters)
{
	MetropiaSpiderDescentTests::FWorld Fixture;
	MetropiaSpiderDescentTests::AdvanceTimers(Fixture.World, 0.01f);
	Fixture.Descent->CancelDescent();
	TestEqual(TEXT("Cancelled while hanging"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Cancelled);
	TestFalse(TEXT("Cancel stops the descent tick"), Fixture.Descent->IsComponentTickEnabled());
	TestFalse(TEXT("Cancel stops the cable tick"), Fixture.Cable->IsComponentTickEnabled());
	TestFalse(TEXT("Cancel hides the cable"), Fixture.Cable->IsVisible());
	MetropiaSpiderDescentTests::AdvanceTimers(Fixture.World, 2.f);
	TestFalse(TEXT("Cancelled cable stays idle after the old timer time"), Fixture.Cable->IsComponentTickEnabled());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpiderHangingIdleSmoothingTest,
	"Metropia.Enemy.SpiderDescent.HangingIdle.NetworkSmoothingIsDisabledOnlyWhileHanging",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSpiderHangingIdleSmoothingTest::RunTest(const FString& Parameters)
{
	// 클라이언트 CMC 스무딩이 틱 없이는 되돌릴 수 없는 메시 자세를 덮어쓰지 못해야 하고, 이후 추격 보간은 원래대로 돌아와야 한다.
	const ENetworkSmoothingMode Expected = AMetropiaEnemyCeilingSpider::StaticClass()->GetDefaultObject<ACharacter>()->GetCharacterMovement()->NetworkSmoothingMode;
	for (const bool bCancel : {false, true})
	{
		MetropiaSpiderDescentTests::FWorld Fixture;
		TestEqual(TEXT("Smoothing is disabled while hanging"), (uint8)Fixture.Spider->GetCharacterMovement()->NetworkSmoothingMode, (uint8)ENetworkSmoothingMode::Disabled);
		if (bCancel)
		{
			Fixture.Descent->CancelDescent();
		}
		else
		{
			Fixture.Spider->ActivateSpider(Fixture.Player);
		}
		TestEqual(TEXT("Smoothing is restored when leaving hanging"), (uint8)Fixture.Spider->GetCharacterMovement()->NetworkSmoothingMode, (uint8)Expected);
	}
	{
		MetropiaSpiderDescentTests::FWorld Fixture;
		Fixture.Spider->ActivateSpider(Fixture.Player);
		Fixture.Advance(9.f);
		TestEqual(TEXT("Descent finished"), Fixture.Descent->GetPhase(), EMetropiaSpiderDescentPhase::Finished);
		TestEqual(TEXT("Smoothing stays restored after landing"), (uint8)Fixture.Spider->GetCharacterMovement()->NetworkSmoothingMode, (uint8)Expected);
	}
	return true;
}

#endif
