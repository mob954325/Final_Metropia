/*
* [261001] 진행 중인 퀘스트와 달성 카운트를 보관하는 DataAsset 추가
*/
// @date 2026-10-01
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MetropiaQuestTypes.h"
#include "MetropiaQuestProgressDataAsset.generated.h"

/**
 * @brief 현재 진행 중인 퀘스트와 달성 카운트를 보관하는 DataAsset
 * @details MetropiaQuestSubsystem이 런타임에 기록한다. 에셋을 만들고 ProjectSettings의 ProgressDataAsset에 지정한다.
 *			Transient라 에셋을 저장해도 진행 상태는 디스크에 남지 않으며, 서브시스템 초기화 때마다 비워진다.
 */
UCLASS()
class METROPIA_API UMetropiaQuestProgressDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly)
	TArray<FMetropiaActiveQuest> ActiveQuests;
};
