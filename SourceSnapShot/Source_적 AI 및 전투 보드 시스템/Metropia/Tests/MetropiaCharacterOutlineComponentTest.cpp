#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Components/SkeletalMeshComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaCharacterOutlineComponentTest,
	"Metropia.Character.OutlineComponentDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaCharacterOutlineComponentTest::RunTest(const FString& Parameters)
{
	const AMetropiaCharacter* CharacterDefaultObject = GetDefault<AMetropiaCharacter>();
	TestNotNull(TEXT("Character CDO exists."), CharacterDefaultObject);
	if (!CharacterDefaultObject)
	{
		return false;
	}

	USkeletalMeshComponent* CharacterMesh = CharacterDefaultObject->GetMesh();
	TestNotNull(TEXT("Main character mesh exists."), CharacterMesh);

	USkeletalMeshComponent* CharacterOutline = CharacterDefaultObject->GetCharacterOutlineMeshComponent();
	TestNotNull(TEXT("Character outline component exists."), CharacterOutline);
	if (!CharacterOutline || !CharacterMesh)
	{
		return false;
	}

	TestEqual(
		TEXT("Outline component has the expected Blueprint component name."),
		CharacterOutline->GetFName(),
		FName(TEXT("Character_Outline")));

	TestTrue(
		TEXT("Outline component is attached to the main character mesh."),
		CharacterOutline->GetAttachParent() == CharacterMesh);

	TestTrue(
		TEXT("Outline component follows the main character mesh pose."),
		CharacterOutline->LeaderPoseComponent.Get() == CharacterMesh);

	TestTrue(
		TEXT("Outline component uses the leader pose component bounds."),
		CharacterOutline->bUseBoundsFromLeaderPoseComponent);

	TestEqual(
		TEXT("Outline component has collision disabled."),
		CharacterOutline->GetCollisionEnabled(),
		ECollisionEnabled::NoCollision);

	return true;
}

#endif
