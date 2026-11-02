#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "TimerManager.h"
#include "UObject/Package.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
#include "Metropia/Animation/MetropiaCookingCustomerAnimInstance.h"
#include "Metropia/Character/Cooking/MetropiaCookingCustomerCharacter.h"
#include "UObject/UnrealType.h"

namespace MetropiaCookingCustomerAnimationTests
{
	struct FScopedCustomer
	{
		FEditorScriptExecutionGuard ScriptExecutionGuard;
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		AMetropiaCookingCustomerCharacter* Customer = nullptr;

		FScopedCustomer()
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			Customer = World->SpawnActor<AMetropiaCookingCustomerCharacter>();
			if (Customer)
			{
				Customer->GetMesh()->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,
					TEXT("/Game/Assets/Characters/MyAlice/SampleModel/SkeletalMeshes/SampleModel.SampleModel")));
				Customer->DispatchBeginPlay();
			}
		}

		~FScopedCustomer()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		UMetropiaCookingCustomerAnimInstance* GetAnimInstance() const
		{
			return Customer ? Cast<UMetropiaCookingCustomerAnimInstance>(Customer->GetMesh()->GetAnimInstance()) : nullptr;
		}

		void Advance(float Speed, float Seconds)
		{
			// 실제 캐릭터의 속도 판정과 메시 애님 그래프를 함께 실행한다.
			Customer->GetCharacterMovement()->Velocity = FVector(Speed, 0.f, 0.f);
			Customer->TickActor(Seconds, LEVELTICK_All, Customer->PrimaryActorTick);
			Customer->GetMesh()->TickAnimation(Seconds, false);
			Customer->GetMesh()->RefreshBoneTransforms();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerStopBlendTest,
	"Metropia.Cooking.CustomerAnimation.BlendsWhenStoppingAndRestarting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerStopBlendTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerAnimationTests::FScopedCustomer Fixture;
	auto* Instance = Fixture.GetAnimInstance();
	if (!TestNotNull(TEXT("Customer uses the native blend graph"), Instance))
	{
		return false;
	}

	Fixture.Advance(0.f, 0.01f);
	Fixture.Advance(150.f, 0.2f);
	TestEqual(TEXT("Moving reaches the full walk pose"), Instance->MoveBlendAlpha, 1.f);
	Fixture.Advance(0.f, 0.1f);
	TestTrue(TEXT("Arrival blends walk into idle instead of snapping"),
		Instance->MoveBlendAlpha > 0.f && Instance->MoveBlendAlpha < 1.f);
	const float StoppingAlpha = Instance->MoveBlendAlpha;
	Fixture.Advance(150.f, 0.01f);
	TestTrue(TEXT("Restart continues from the current blended pose"),
		Instance->MoveBlendAlpha > StoppingAlpha && Instance->MoveBlendAlpha < 1.f);
	Fixture.Advance(150.f, 0.2f);
	Fixture.Advance(0.f, 0.31f);
	TestEqual(TEXT("Stopping finishes within the configured blend time"), Instance->MoveBlendAlpha, 0.f);
	TestTrue(TEXT("The blend graph evaluates skeletal poses"), Fixture.Customer->GetMesh()->GetBoneSpaceTransforms().Num() > 0);

	// 0초 설정은 기존 즉시 전환 동작을 제공한다.
	FindFProperty<FFloatProperty>(AMetropiaCookingCustomerCharacter::StaticClass(),
		TEXT("MoveAnimationBlendOutSeconds"))->SetPropertyValue_InContainer(Fixture.Customer, 0.f);
	Fixture.Advance(150.f, 0.2f);
	Fixture.Advance(0.f, 0.01f);
	TestEqual(TEXT("Zero blend time stops immediately"), Instance->MoveBlendAlpha, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerEatingBlendTest,
	"Metropia.Cooking.CustomerAnimation.PreservesEatingTransitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerEatingBlendTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerAnimationTests::FScopedCustomer Fixture;
	auto* Instance = Fixture.GetAnimInstance();
	if (!TestNotNull(TEXT("Customer animation instance exists"), Instance))
	{
		return false;
	}

	Fixture.Advance(150.f, 0.2f);
	Fixture.Customer->StartEatingAnimation();
	Fixture.Advance(150.f, 0.05f);
	TestTrue(TEXT("Eating blends in smoothly"), Instance->EatingBlendAlpha > 0.f && Instance->EatingBlendAlpha < 1.f);
	Fixture.Advance(150.f, 0.2f);
	TestEqual(TEXT("Eating takes priority over walking"), Instance->EatingBlendAlpha, 1.f);
	Fixture.Customer->StopEatingAnimation();
	Fixture.Advance(0.f, 0.05f);
	TestTrue(TEXT("Eating blends back to locomotion smoothly"), Instance->EatingBlendAlpha > 0.f && Instance->EatingBlendAlpha < 1.f);
	Fixture.Advance(0.f, 0.4f);
	TestEqual(TEXT("Eating finishes blending out"), Instance->EatingBlendAlpha, 0.f);
	TestEqual(TEXT("Customer returns to idle after eating"), Instance->MoveBlendAlpha, 0.f);

	// 식사 애님이 없는 설정에서도 대기·이동 판정을 계속 사용한다.
	FindFProperty<FObjectPropertyBase>(AMetropiaCookingCustomerCharacter::StaticClass(),
		TEXT("EatingAnimation"))->SetObjectPropertyValue_InContainer(Fixture.Customer, nullptr);
	Fixture.Customer->StartEatingAnimation();
	Fixture.Advance(150.f, 0.2f);
	TestEqual(TEXT("Missing eating animation keeps locomotion active"), Instance->EatingBlendAlpha, 0.f);
	TestEqual(TEXT("Missing eating animation can still walk"), Instance->MoveBlendAlpha, 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerWaitingIdleTest,
	"Metropia.Cooking.CustomerAnimation.PicksWaitingIdleWhenEnteringWaiting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerWaitingIdleTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerAnimationTests::FScopedCustomer Fixture;
	if (!TestNotNull(TEXT("Customer exists"), Fixture.Customer))
	{
		return false;
	}

	AMetropiaCookingCustomerCharacter* Customer = Fixture.Customer;
	UAnimSequence* IdleA = NewObject<UAnimSequence>(GetTransientPackage(), TEXT("WaitingIdleA"));
	UAnimSequence* IdleB = NewObject<UAnimSequence>(GetTransientPackage(), TEXT("WaitingIdleB"));

	// 후보가 없으면 기존 Idle을 그대로 쓴다.
	Customer->SetState(EMetropiaCookingCustomerState::Waiting);
	TestNull(TEXT("No candidates keeps the default idle"), Customer->CurrentWaitingIdle.Get());

	// 대기 전에는 고르지 않고, 비어 있는 항목은 건너뛴다.
	Customer->SetState(EMetropiaCookingCustomerState::MovingToTable);
	Customer->WaitingIdleAnimations = {IdleA, nullptr, IdleB};
	TestNull(TEXT("Nothing is picked before waiting starts"), Customer->CurrentWaitingIdle.Get());

	bool bPickedA = false;
	bool bPickedB = false;
	for (int32 Attempt = 0; Attempt < 128; ++Attempt)
	{
		Customer->SetState(EMetropiaCookingCustomerState::MovingToTable);
		Customer->SetState(EMetropiaCookingCustomerState::Waiting);
		UAnimSequenceBase* Picked = Customer->CurrentWaitingIdle.Get();
		TestTrue(TEXT("A candidate is picked when waiting starts"), Picked == IdleA || Picked == IdleB);
		bPickedA |= Picked == IdleA;
		bPickedB |= Picked == IdleB;
	}
	TestTrue(TEXT("Every candidate can be picked"), bPickedA && bPickedB);

	// 대기하는 동안(식사·퇴장 포함) 고른 Idle이 바뀌지 않는다.
	UAnimSequenceBase* Picked = Customer->CurrentWaitingIdle.Get();
	Customer->SetState(EMetropiaCookingCustomerState::Waiting);
	Customer->StartEatingAnimation();
	Customer->SetState(EMetropiaCookingCustomerState::Leaving);
	TestEqual(TEXT("The picked idle stays for the rest of the visit"), Customer->CurrentWaitingIdle.Get(), Picked);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerReactionTest,
	"Metropia.Cooking.CustomerAnimation.PlaysServeReactionBeforeLeaving",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerReactionTest::RunTest(const FString& Parameters)
{
	MetropiaCookingCustomerAnimationTests::FScopedCustomer Fixture;
	auto* Instance = Fixture.GetAnimInstance();
	if (!TestNotNull(TEXT("Customer animation instance exists"), Instance))
	{
		return false;
	}

	AMetropiaCookingCustomerCharacter* Customer = Fixture.Customer;
	UAnimSequenceBase* Reaction = Customer->IdleAnimation;
	if (!TestNotNull(TEXT("A real sequence is available as the reaction"), Reaction))
	{
		return false;
	}
	FTimerManager& Timers = Fixture.World->GetTimerManager();

	// 반응 애님이 비어 있으면 기다리지 않고 바로 떠난다.
	Customer->SetServeSucceeded(true);
	Customer->StartDeparture();
	TestFalse(TEXT("Empty slot does not start a reaction"), Customer->bIsReacting);
	TestFalse(TEXT("Empty slot does not delay leaving"), Timers.IsTimerActive(Customer->ReactionTimerHandle));

	// 서빙 결과에 맞는 슬롯만 쓴다. 성공 슬롯만 채워 두면 실패 결과에서는 반응이 없다.
	Customer->SuccessReactionAnimation = Reaction;
	Customer->SetServeSucceeded(false);
	Customer->StartDeparture();
	TestFalse(TEXT("A failed serve does not use the success reaction"), Customer->bIsReacting);

	Customer->SetServeSucceeded(true);
	Customer->StartDeparture();
	TestTrue(TEXT("A successful serve starts the reaction"), Customer->bIsReacting);
	TestTrue(TEXT("The animation instance is reacting"), Instance->IsReacting());
	if (TestTrue(TEXT("Leaving waits for the reaction"), Timers.IsTimerActive(Customer->ReactionTimerHandle)))
	{
		TestEqual(TEXT("Leaving waits for the reaction length"),
			Timers.GetTimerRate(Customer->ReactionTimerHandle),
			Reaction->GetPlayLength() / FMath::Abs(Reaction->RateScale), 0.01f);
	}

	Fixture.Advance(0.f, 0.05f);
	TestTrue(TEXT("Reaction blends in smoothly"), Instance->ReactionBlendAlpha > 0.f && Instance->ReactionBlendAlpha < 1.f);
	Fixture.Advance(0.f, 0.3f);
	TestEqual(TEXT("Reaction takes priority once blended in"), Instance->ReactionBlendAlpha, 1.f);

	// 반응이 끝나면 레이어를 걷어 내고 다시 한 번 시작할 수 있다.
	Customer->FinishReactionAndDepart();
	TestFalse(TEXT("Finishing clears the reacting flag"), Customer->bIsReacting);
	Fixture.Advance(0.f, 0.05f);
	TestTrue(TEXT("Reaction blends out smoothly"), Instance->ReactionBlendAlpha > 0.f && Instance->ReactionBlendAlpha < 1.f);
	Fixture.Advance(0.f, 0.3f);
	TestEqual(TEXT("Reaction finishes blending out"), Instance->ReactionBlendAlpha, 0.f);

	// 반응 중에는 중복 요청이 타이머를 다시 걸지 않는다.
	Customer->StartDeparture();
	const float FirstRemaining = Timers.GetTimerRemaining(Customer->ReactionTimerHandle);
	Fixture.Advance(0.f, 0.1f);
	Customer->StartDeparture();
	TestTrue(TEXT("A repeated request does not restart the wait"),
		Timers.GetTimerRemaining(Customer->ReactionTimerHandle) <= FirstRemaining);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaCookingCustomerReactionTableTest,
	"Metropia.Cooking.CustomerAnimation.KeepsTableOccupiedUntilReactionEnds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCookingCustomerReactionTableTest::RunTest(const FString& Parameters)
{
	// 재생 배율 1과 2 모두 반응이 끝나는 시점에 테이블이 비워진다. 배율 2는 대기 시간이 절반이어야 한다.
	for (const float PlayRate : {1.f, 2.f})
	{
		MetropiaCookingCustomerAnimationTests::FScopedCustomer Fixture;
		auto* Instance = Fixture.GetAnimInstance();
		if (!TestNotNull(TEXT("Customer animation instance exists"), Instance))
		{
			return false;
		}

		AMetropiaCookingCustomerCharacter* Customer = Fixture.Customer;
		UClass* CustomerClass = AMetropiaCookingCustomerCharacter::StaticClass();
		UAnimSequenceBase* Reaction = Cast<UAnimSequenceBase>(FindFProperty<FObjectPropertyBase>(CustomerClass,
			TEXT("IdleAnimation"))->GetObjectPropertyValue_InContainer(Customer));
		if (!TestNotNull(TEXT("A real sequence is available as the reaction"), Reaction))
		{
			return false;
		}
		FindFProperty<FObjectPropertyBase>(CustomerClass, TEXT("SuccessReactionAnimation"))
			->SetObjectPropertyValue_InContainer(Customer, Reaction);
		FindFProperty<FFloatProperty>(CustomerClass, TEXT("SuccessReactionPlayRate"))
			->SetPropertyValue_InContainer(Customer, PlayRate);

		AMeropiaCookingCustomerTableActor* Table = Fixture.World->SpawnActor<AMeropiaCookingCustomerTableActor>();
		Customer->SetAssignedTable(Table);
		Table->SetCustomer(Customer);
		TestFalse(TEXT("A seated customer occupies the table"), Table->IsEmpty());

		const float Duration = Reaction->GetPlayLength() / (FMath::Abs(Reaction->RateScale) * PlayRate);
		FTimerManager& Timers = Fixture.World->GetTimerManager();

		Customer->SetState(EMetropiaCookingCustomerState::Leaving);
		Customer->SetServeSucceeded(true);
		Customer->LeaveTable();
		TestTrue(TEXT("The customer reacts before leaving"), Instance->IsReacting());
		TestFalse(TEXT("The table stays occupied while the customer reacts"), Table->IsEmpty());

		// 방금 건 타이머는 첫 Tick에서 활성화되므로 작은 dt로 먼저 한 번 진행한다.
		++GFrameCounter;
		Timers.Tick(KINDA_SMALL_NUMBER);
		++GFrameCounter;
		Timers.Tick(Duration * 0.9f);
		TestFalse(TEXT("The table stays occupied until the reaction ends"), Table->IsEmpty());

		++GFrameCounter;
		Timers.Tick(Duration * 0.2f);
		TestTrue(TEXT("The table is released once the reaction ends"), Table->IsEmpty());
		TestFalse(TEXT("The reaction layer is removed when leaving starts"), Instance->IsReacting());
	}
	return true;
}

#endif
