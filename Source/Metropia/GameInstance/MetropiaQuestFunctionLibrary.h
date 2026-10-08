/*
* [261001] 퀘스트 발급·달성 카운트 조작용 정적 함수 라이브러리 추가
*/
// @date 2026-10-01
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Metropia/Quest/MetropiaQuestTypes.h"
#include "MetropiaQuestFunctionLibrary.generated.h"

class UMetropiaQuestSubsystem;

/**
 * @brief 퀘스트 발급과 달성 카운트 조작 함수가 모여있는 클래스
 * @details MetropiaQuestSubsystem을 찾아서 함수를 호출한다. 어디서든 WorldContext만 있으면 호출할 수 있다.
 */
UCLASS()
class METROPIA_API UMetropiaQuestFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static UMetropiaQuestSubsystem* GetMetropiaQuestSubsystem(const UObject* WorldContextObject);

	// 퀘스트를 발급한다. DT에 없거나 이미 진행 중이면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool IssueQuest(const UObject* WorldContextObject, FName QuestId);

	// 달성 카운트를 Amount만큼 더한다. 진행 중이 아니면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool AddQuestProgress(const UObject* WorldContextObject, FName QuestId, int32 Amount = 1);

	// 달성 카운트를 직접 지정한다. 진행 중이 아니면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool SetQuestProgress(const UObject* WorldContextObject, FName QuestId, int32 NewCount);

	// 진행 목록에서 퀘스트를 제거한다. 진행 중이 아니면 거짓.
	UFUNCTION(BlueprintCallable, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool RemoveQuest(const UObject* WorldContextObject, FName QuestId);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool IsQuestActive(const UObject* WorldContextObject, FName QuestId);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool IsQuestCompleted(const UObject* WorldContextObject, FName QuestId);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool GetQuestProgress(const UObject* WorldContextObject, FName QuestId, int32& OutCurrentCount, int32& OutTargetCount);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static bool GetQuestRow(const UObject* WorldContextObject, FName QuestId, FMetropiaQuestTableRow& OutRow);

	UFUNCTION(BlueprintPure, Category="Metropia|Quest", meta=(WorldContext="WorldContextObject"))
	static TArray<FMetropiaActiveQuest> GetActiveQuests(const UObject* WorldContextObject);
};
