#if WITH_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Metropia/Audio/MetropiaNodemapSound.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMetropiaNodemapSoundMappingTest,
	"Metropia.Audio.NodemapSoundMapping",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaNodemapSoundMappingTest::RunTest(const FString& Parameters)
{
	TestEqual(
		TEXT("Clicking a nodemap node uses the nodemap click UI sound."),
		FMetropiaNodemapSound::GetSoundId(EMetropiaNodemapSoundEvent::Click),
		FName(TEXT("UI_Nodemap_Click")));

	TestEqual(
		TEXT("Opening the nodemap uses the nodemap open UI sound."),
		FMetropiaNodemapSound::GetSoundId(EMetropiaNodemapSoundEvent::Open),
		FName(TEXT("UI_Nodemap_Open")));

	TestEqual(
		TEXT("Closing the nodemap uses the nodemap close UI sound."),
		FMetropiaNodemapSound::GetSoundId(EMetropiaNodemapSoundEvent::Close),
		FName(TEXT("UI_Nodemap_Close")));

	TestEqual(
		TEXT("Moving between nodemap nodes uses the nodemap move SFX."),
		FMetropiaNodemapSound::GetSoundId(EMetropiaNodemapSoundEvent::Move),
		FName(TEXT("SFX_Nodemap_Move")));

	TestEqual(
		TEXT("Click sound is routed through the UI sound category."),
		FMetropiaNodemapSound::GetCategory(EMetropiaNodemapSoundEvent::Click),
		EMetropiaSoundCategory::UI);

	TestEqual(
		TEXT("Move sound is routed through the SFX sound category."),
		FMetropiaNodemapSound::GetCategory(EMetropiaNodemapSoundEvent::Move),
		EMetropiaSoundCategory::SFX);

	return true;
}

#endif
