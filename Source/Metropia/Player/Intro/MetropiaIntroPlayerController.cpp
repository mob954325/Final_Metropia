/*
* [260921] 인트로 시퀀스 생성 책임을 PlayerController로 이동
* [260921] 시스템 위젯 컨트롤러 헤더 경로와 생성 클래스를 통일
* [260922] 옵션 위젯 컨트롤러 컴포넌트 등록
* @date 2026-09-21
* @date 2026-09-22
*/

#include "Metropia/Player/Intro/MetropiaIntroPlayerController.h"

#include "Metropia/Components/UI/Intro/MetropiaIntroButtonController.h"
#include "Metropia/Components/UI/Common/MetropiaOptionWidgetController.h"
#include "Metropia/Components/UI/Common/MetropiaSystemWidgetController.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"

AMetropiaIntroPlayerController::AMetropiaIntroPlayerController()
{
	MetropiaSystemWidgetController = CreateDefaultSubobject<UMetropiaSystemWidgetController>(TEXT("MetropiaSystemWidgetController"));
	OptionWidgetControllerComponent = CreateDefaultSubobject<UMetropiaOptionWidgetController>(TEXT("OptionWidgetControllerComponent"));
	IntroButtonController = CreateDefaultSubobject<UMetropiaIntroButtonController>(TEXT("IntroButtonController"));
}

bool AMetropiaIntroPlayerController::CreateNewPlaySequencePlayer()
{
	if (!IsValid(NewPlaySequenceAsset))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("NewPlaySequenceAsset is not valid"));
		return false;
	}

	FMovieSceneSequencePlaybackSettings Settings;
	Settings.bAutoPlay = false;
	Settings.LoopCount.Value = 0;
	Settings.PlayRate = 1.0f;

	ALevelSequenceActor* OutSequenceActor = nullptr;
	ULevelSequencePlayer* OutSequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(
		this,
		NewPlaySequenceAsset.Get(),
		Settings,
		OutSequenceActor);

	if (!IsValid(OutSequencePlayer))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("Failed to create NewPlaySequencePlayer"));
		return false;
	}

	SequencePlayer = OutSequencePlayer;
	SequenceActor = OutSequenceActor;
	return true;
}

ULevelSequencePlayer* AMetropiaIntroPlayerController::GetNewPlaySequencePlayer() const
{
	return SequencePlayer.Get();
}

ALevelSequenceActor* AMetropiaIntroPlayerController::GetNewPlaySequenceActor() const
{
	return SequenceActor.Get();
}

UMetropiaIntroButtonController* AMetropiaIntroPlayerController::GetIntroButtonController() const
{
	return IntroButtonController.Get();
}
