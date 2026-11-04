/*
* [261103] 로딩 문구 카테고리를 FName에서 EMetropiaLoadingTipCategory 열거형으로 변경
* [261103] 클릭 대기 여부를 전환 규칙별로 설정하고, 일치하는 규칙이 없을 때의 기본값을 DA에 둠
* [261103] 로딩 완료 후 클릭 대기 여부 옵션 추가
* [261103] 로딩 문구 DT 행, 레벨 전환 규칙, 우측 하단 상태 문구를 정의하는 로딩 화면 DA 추가
* @date 2026-11-03
*/
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "MetropiaLoadingScreenDataAsset.generated.h"

// 로딩 화면 중앙 문구의 상황별 카테고리.
UENUM(BlueprintType)
enum class EMetropiaLoadingTipCategory : uint8
{
	Default,
	Intro,
	Cooking,
	Dungeon,
};

// 로딩 화면 중앙 문구 DT의 행. 같은 Category의 행 중 하나를 랜덤으로 표시한다.
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaLoadingTipRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loading")
	EMetropiaLoadingTipCategory Category = EMetropiaLoadingTipCategory::Default;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loading", meta=(MultiLine="true"))
	FText Text;
};

// 어떤 레벨에서 어떤 레벨로 넘어갈 때 사용할 문구 카테고리와 상태 이름.
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaLoadingTransition
{
	GENERATED_BODY()

	// 비어 있으면 모든 출발 레벨과 일치한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading")
	TSoftObjectPtr<UWorld> FromLevel;

	// 비어 있으면 모든 도착 레벨과 일치한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading")
	TSoftObjectPtr<UWorld> ToLevel;

	// TipTable 행의 Category 값.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading")
	EMetropiaLoadingTipCategory TipCategory = EMetropiaLoadingTipCategory::Default;

	// StatusTexts의 키.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading")
	FName StatusName;

	// 끄면 로딩이 끝나는 즉시 클릭 없이 로딩 화면을 닫는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading")
	bool bWaitForClick = true;
};

/**
 * @details 로딩 화면의 문구 선택 규칙. 위에서부터 처음 일치하는 Transitions 항목을 사용한다.
 */
UCLASS(BlueprintType)
class METROPIA_API UMetropiaLoadingScreenDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading|Tip", meta=(RequiredAssetDataTags="RowStructure=/Script/Metropia.MetropiaLoadingTipRow"))
	TObjectPtr<UDataTable> TipTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading|Transition")
	TArray<FMetropiaLoadingTransition> Transitions;

	// 일치하는 Transitions 항목이 없을 때 사용한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading|Transition")
	EMetropiaLoadingTipCategory DefaultTipCategory = EMetropiaLoadingTipCategory::Default;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading|Transition")
	FName DefaultStatusName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading|Transition")
	bool bDefaultWaitForClick = true;

	// 로딩 화면 호출 시 사용할 이름과 우측 하단 문구의 1:1 대응.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading|Status")
	TMap<FName, FText> StatusTexts;

	// 로딩 완료 후 클릭 대기 중 우측 하단 문구.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading|Status")
	FText CompletedStatusText = NSLOCTEXT("MetropiaLoading", "CompletedStatus", "아무데나 클릭하여 넘어가기...");

	// 로딩이 빨리 끝나도 로딩 중 구성을 유지하는 최소 시간.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loading|Status", meta=(ClampMin="0.0", Units="s"))
	float MinLoadingStateDuration = 3.f;

	/*
	* @Briefs 레벨 전환에 맞는 중앙 문구, 우측 하단 문구, 클릭 대기 여부를 고른다.
	* @Details OverrideStatusName이 있으면 전환 규칙의 StatusName 대신 사용한다.
	*/
	void ResolveLoadingTexts(const FString& FromMapName, const FString& ToMapName, FName OverrideStatusName, FText& OutTipText, FText& OutStatusText, bool& bOutWaitForClick) const;

private:
	static bool MatchesLevel(const TSoftObjectPtr<UWorld>& Level, const FString& MapName);
	FText PickRandomTip(EMetropiaLoadingTipCategory Category) const;
};
