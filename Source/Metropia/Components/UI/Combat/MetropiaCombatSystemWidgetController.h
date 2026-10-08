/*
* [260921] 마우스 조준 추적 활성화 책임을 전투 위젯 컨트롤러로 이동
* [261002] 결과창 탐험 경로 영상을 맵별로 지정하고 결과창이 받아가는 함수 추가
* @date 2026-09-21
* @date 2026-10-02
*/

/*
 * @details
 * @details [261002] 전투 결과창이 재생할 탐험 경로 영상을 맵별로 들고 있다가 결과창에 넘겨준다.
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaCombatSystemWidgetController.generated.h"

class UFileMediaSource;
class UWorld;

// 한 맵의 결과창 탐험 경로 영상 묶음
USTRUCT(BlueprintType)
struct FMetropiaResultVideoSet
{
	GENERATED_BODY()

	// 탈출 성공 결과창에서 재생할 영상
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UFileMediaSource> Success = nullptr;

	// 사망 실패 결과창에서 재생할 영상
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UFileMediaSource> Fail = nullptr;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaCombatSystemWidgetController : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UMetropiaCombatSystemWidgetController();

	// 마우스 포인터를 따라 캐릭터가 회전하는 전투 컴포넌트 활성 여부를 설정한다
	UFUNCTION(BlueprintCallable)
	void SetCombatChaseComponent(bool bActive);

	/**
	 * @brief 현재 맵에 지정된 결과창 탐험 경로 영상을 돌려준다.
	 * @details 현재 맵이 PathHistoryVideosByMap에 없거나 해당 영상이 비어 있으면 DefaultPathHistoryVideos를 쓴다.
	 * @param bSuccess true면 탈출 성공 영상, false면 사망 실패 영상
	 */
	UFUNCTION(BlueprintCallable, Category="Result")
	UFileMediaSource* GetPathHistoryVideo(bool bSuccess) const;

protected:
	// 맵별 지정이 없을 때 쓰는 결과창 영상
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Result")
	FMetropiaResultVideoSet DefaultPathHistoryVideos;

	// 맵별 결과창 영상. 키는 영상을 따로 재생할 레벨(PIE 접두어는 무시하고 비교한다)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Result")
	TMap<TSoftObjectPtr<UWorld>, FMetropiaResultVideoSet> PathHistoryVideosByMap;

private:
	static UFileMediaSource* SelectVideo(const FMetropiaResultVideoSet& VideoSet, bool bSuccess);
};
