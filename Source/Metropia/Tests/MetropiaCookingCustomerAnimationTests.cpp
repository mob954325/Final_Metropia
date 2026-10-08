#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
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

#endif
