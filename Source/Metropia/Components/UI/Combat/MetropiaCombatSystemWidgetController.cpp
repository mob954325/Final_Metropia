/*
* [260930] IsDead 직접 호출로 인한 인터페이스 assert 크래시를 Execute_IsDead 호출로 수정
* [260929] 사망한 플레이어의 마우스 추적 재활성화 차단
* [260921] 마우스 조준 추적 활성화 책임을 전투 위젯 컨트롤러로 이동
* [261002] 현재 맵에 맞는 결과창 탐험 경로 영상을 찾아 돌려주는 GetPathHistoryVideo 추가
* @date 2026-10-02
*/

#include "MetropiaCombatSystemWidgetController.h"

#include "Engine/World.h"
#include "FileMediaSource.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Components/Character/MetropiaCombatMouseChasing.h"
#include "UObject/Package.h"

UMetropiaCombatSystemWidgetController::UMetropiaCombatSystemWidgetController()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaCombatSystemWidgetController::SetCombatChaseComponent(const bool bActive)
{
	const APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	AMetropiaCharacter* MetropiaCharacter = IsValid(PlayerController)
		? Cast<AMetropiaCharacter>(PlayerController->GetPawn())
		: nullptr;
	if (!IsValid(MetropiaCharacter))
	{
		return;
	}
	
	// 죽었을때는 무시한다.
	if (bActive && IMetropiaCombatInterface::Execute_IsDead(MetropiaCharacter))
	{
		return;
	}

	if (UMetropiaCombatMouseChasing* CombatMouseChasingComponent =
		MetropiaCharacter->FindComponentByClass<UMetropiaCombatMouseChasing>())
	{
		CombatMouseChasingComponent->SetActive(bActive);
	}
}

UFileMediaSource* UMetropiaCombatSystemWidgetController::GetPathHistoryVideo(const bool bSuccess) const
{
	const UWorld* World = GetWorld();
	if (IsValid(World))
	{
		// PIE에서는 월드 패키지 이름 앞에 UEDPIE_N_ 접두어가 붙으므로 떼고 비교한다.
		const FString CurrentMapName = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName());
		for (const TPair<TSoftObjectPtr<UWorld>, FMetropiaResultVideoSet>& MapVideos : PathHistoryVideosByMap)
		{
			if (MapVideos.Key.GetLongPackageName() != CurrentMapName)
			{
				continue;
			}

			if (UFileMediaSource* MapVideo = SelectVideo(MapVideos.Value, bSuccess))
			{
				return MapVideo;
			}
			break;
		}
	}

	return SelectVideo(DefaultPathHistoryVideos, bSuccess);
}

UFileMediaSource* UMetropiaCombatSystemWidgetController::SelectVideo(const FMetropiaResultVideoSet& VideoSet, const bool bSuccess)
{
	return bSuccess ? VideoSet.Success.Get() : VideoSet.Fail.Get();
}
