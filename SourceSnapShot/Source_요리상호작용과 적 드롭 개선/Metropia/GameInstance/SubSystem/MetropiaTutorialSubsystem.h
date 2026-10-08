// 실행 단발성 용도로 GISub로 만들었습니다.
// 로컬 저장용도로는 SaveGame을 써야한다고 들었습니다.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaTutorialSubsystem.generated.h"

/**
 * @class : 튜토리얼 완료 여부를 기록하는 게임 인스턴스 서브시스템
 * @detail : 완료된 튜토리얼 Id를 TSet에 담아 런타임 동안 조회·기록·초기화한다. 영구 저장이 아닌 실행 단발성 용도다.
 * @author : 강성근
 */
UCLASS()
class METROPIA_API UMetropiaTutorialSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	// 특정 튜토리얼이 완료되었는지 확인
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	bool IsTutorialCompleted(FName TutorialId) const;

	// 특정 튜토리얼 완료 처리
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void MarkTutorialCompleted(FName TutorialId);

	// 특정 튜토리얼 완료 상태 제거
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void ResetTutorial(FName TutorialId);

	// 모든 튜토리얼 완료 상태 제거
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void ResetAllTutorials();
	
private:
	// 런타임 저장소
	UPROPERTY()
	TSet<FName> CompletedTutorialIds;
};
