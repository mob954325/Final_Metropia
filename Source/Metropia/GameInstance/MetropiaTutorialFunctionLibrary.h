/*
* [261006] 튜토리얼 완료 조회·기록·초기화용 정적 함수 라이브러리 추가
* @date 2026-10-06
*/
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaTutorialFunctionLibrary.generated.h"

class UMetropiaTutorialSubsystem;

/**
 * @brief 튜토리얼 완료 상태를 관리하는 정적 함수 라이브러리
 * @details WorldContext의 GameInstance에 있는 서브시스템을 사용한다. 완료 상태는 게임 실행 중에만 유지된다.
 */
UCLASS()
class METROPIA_API UMetropiaTutorialFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// 월드나 GameInstance가 없으면 nullptr를 반환한다.
	UFUNCTION(BlueprintPure, Category="Metropia|Tutorial", meta=(WorldContext="WorldContextObject"))
	static UMetropiaTutorialSubsystem* GetMetropiaTutorialSubsystem(const UObject* WorldContextObject);

	// 완료된 ID인지 조회한다. 서브시스템이 없거나 ID가 None이면 거짓.
	UFUNCTION(BlueprintPure, Category="Metropia|Tutorial", meta=(WorldContext="WorldContextObject"))
	static bool IsTutorialCompleted(const UObject* WorldContextObject, FName TutorialId);

	// 완료를 기록한다. 서브시스템이 없거나 ID가 None이면 거짓. 이미 완료된 ID도 참을 반환한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Tutorial", meta=(WorldContext="WorldContextObject"))
	static bool MarkTutorialCompleted(const UObject* WorldContextObject, FName TutorialId);

	// 해당 ID의 완료 기록을 제거한다. 서브시스템이 없거나 ID가 None이면 거짓. 기록이 없어도 참을 반환한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Tutorial", meta=(WorldContext="WorldContextObject"))
	static bool ResetTutorial(const UObject* WorldContextObject, FName TutorialId);

	// 모든 완료 기록을 제거한다. 서브시스템이 없으면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Tutorial", meta=(WorldContext="WorldContextObject"))
	static bool ResetAllTutorials(const UObject* WorldContextObject);
};
