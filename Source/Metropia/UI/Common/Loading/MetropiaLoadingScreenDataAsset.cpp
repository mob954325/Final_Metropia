/*
* [261103] 카테고리 열거형으로 문구 후보 필터링
* [261103] 일치한 전환 규칙의 클릭 대기 여부 반환 추가
* [261103] 레벨 전환 규칙에 따른 로딩 문구 랜덤 선택과 상태 문구 조회 추가
* @date 2026-11-03
*/
#include "MetropiaLoadingScreenDataAsset.h"

#include "Misc/PackageName.h"

void UMetropiaLoadingScreenDataAsset::ResolveLoadingTexts(const FString& FromMapName, const FString& ToMapName, FName OverrideStatusName, FText& OutTipText, FText& OutStatusText, bool& bOutWaitForClick) const
{
	EMetropiaLoadingTipCategory TipCategory = DefaultTipCategory;
	FName StatusName = DefaultStatusName;
	bOutWaitForClick = bDefaultWaitForClick;

	const FString FromShortName = FPackageName::GetShortName(FromMapName);
	const FString ToShortName = FPackageName::GetShortName(ToMapName);
	for (const FMetropiaLoadingTransition& Transition : Transitions)
	{
		if (MatchesLevel(Transition.FromLevel, FromShortName) && MatchesLevel(Transition.ToLevel, ToShortName))
		{
			TipCategory = Transition.TipCategory;
			StatusName = Transition.StatusName;
			bOutWaitForClick = Transition.bWaitForClick;
			break;
		}
	}

	if (!OverrideStatusName.IsNone())
	{
		StatusName = OverrideStatusName;
	}

	OutTipText = PickRandomTip(TipCategory);

	const FText* StatusText = StatusTexts.Find(StatusName);
	OutStatusText = StatusText ? *StatusText : FText::GetEmpty();
}

bool UMetropiaLoadingScreenDataAsset::MatchesLevel(const TSoftObjectPtr<UWorld>& Level, const FString& MapName)
{
	return Level.IsNull() || Level.GetAssetName() == MapName;
}

FText UMetropiaLoadingScreenDataAsset::PickRandomTip(EMetropiaLoadingTipCategory Category) const
{
	if (!TipTable)
	{
		return FText::GetEmpty();
	}

	TArray<const FMetropiaLoadingTipRow*> Candidates;
	TipTable->ForeachRow<FMetropiaLoadingTipRow>(TEXT("MetropiaLoadingTip"), [&Candidates, Category](const FName&, const FMetropiaLoadingTipRow& Row)
	{
		if (Row.Category == Category)
		{
			Candidates.Add(&Row);
		}
	});

	if (Candidates.IsEmpty())
	{
		return FText::GetEmpty();
	}

	return Candidates[FMath::RandRange(0, Candidates.Num() - 1)]->Text;
}
