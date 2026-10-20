/*
* [261014] 튜토리얼 함수 라이브러리를 이관해 진행 완료 조회·기록·초기화용 정적 함수 라이브러리 추가
*/
// @date 2026-10-14
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaGameProgressFunctionLibrary.generated.h"

class UMetropiaGameProgressSubsystem;

/**
 * @brief 진행 완료 상태를 관리하는 정적 함수 라이브러리
 * @details WorldContext의 GameInstance에 있는 서브시스템을 사용한다. 완료 상태는 게임 실행 중에만 유지된다.
 * @authors 이성호, 강성근
 */
UCLASS()
class METROPIA_API UMetropiaGameProgressFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// 월드나 GameInstance가 없으면 nullptr를 반환한다.
	UFUNCTION(BlueprintPure, Category="Metropia|Progress", meta=(WorldContext="WorldContextObject"))
	static UMetropiaGameProgressSubsystem* GetMetropiaGameProgressSubsystem(const UObject* WorldContextObject);

	// 완료된 ID인지 조회한다. 서브시스템이 없거나 ID가 None이면 거짓.
	UFUNCTION(BlueprintPure, Category="Metropia|Progress", meta=(WorldContext="WorldContextObject"))
	static bool IsProgressCompleted(const UObject* WorldContextObject, FName ProgressId);

	// 완료를 기록한다. 서브시스템이 없거나 ID가 None이면 거짓. 이미 완료된 ID도 참을 반환한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress", meta=(WorldContext="WorldContextObject"))
	static bool MarkProgressCompleted(const UObject* WorldContextObject, FName ProgressId);

	// 해당 ID의 완료 기록을 제거한다. 서브시스템이 없거나 ID가 None이면 거짓. 기록이 없어도 참을 반환한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress", meta=(WorldContext="WorldContextObject"))
	static bool ResetProgressCompleted(const UObject* WorldContextObject, FName ProgressId);

	// 모든 완료 기록을 제거한다. 서브시스템이 없으면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Progress", meta=(WorldContext="WorldContextObject"))
	static bool ResetAllProgressCompleted(const UObject* WorldContextObject);
};
