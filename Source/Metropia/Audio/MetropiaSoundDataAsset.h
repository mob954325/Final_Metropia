/*
* [261003] 카테고리별 사운드 채널(동시 재생 수) 설정 추가
*/
// @date 2026-10-03
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MetropiaSoundTypes.h"
#include "MetropiaSoundDataAsset.generated.h"

/**
 * @brief MetropiaSoundEnty 모음 DataAsset
 * @author 이성호
 * @details 실제 게임에서 사용할 사운드 데이터 모음이다.
 *			해당 에셋 데이터를 생성하고 ProjectSettings에 DefaultSoundDataAsset로 추가하여 사용한다.
 *			카테고리(BGM/AMB/SFX/UI/System)별 채널 수도 함께 보관한다.
 */
UCLASS()
class METROPIA_API UMetropiaSoundDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	// 채널 수 하한. 0 이하는 엔진 동시성 그룹이 허용하지 않는다.
	static constexpr int32 MinChannelCount = 1;
	// 에디터 입력 상한. 의도치 않은 큰 값 방지용이며 엔진 한계와는 무관하다.
	static constexpr int32 MaxChannelCount = 64;

	// 지정하지 않았을 때 쓰는 카테고리별 기본 채널 수
	static int32 GetDefaultChannelCount(EMetropiaSoundCategory Category);

	// 카테고리에 설정된 채널 수. 설정이 없으면 기본값을 돌려준다.
	int32 GetChannelCount(EMetropiaSoundCategory Category) const;

	// 채널 수를 [MinChannelCount, MaxChannelCount]로 보정해 저장한다.
	void SetChannelCount(EMetropiaSoundCategory Category, int32 InChannelCount);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FMetropiaSoundEntry> SoundEntries;

	// 카테고리별 동시 재생 가능 채널 수. 가득 차면 가장 오래된 소리부터 끊고 새 소리를 재생한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Channel")
	TMap<EMetropiaSoundCategory, int32> ChannelCounts;
};
