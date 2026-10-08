/*
* [260805] DT2Fragment 툴 위젯 신규 작성
*/

/**
 * @brief	DT2Fragment 툴 화면. 입력 4개는 IDetailsView 가 그리고 결과 목록만 직접 그린다.
 * @date	2026-08-05
 */

#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "DT2FragTypes.h"

class IDetailsView;
class SVerticalBox;
class UDT2FragToolParams;

class SDT2FragToolWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDT2FragToolWidget) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SDT2FragToolWidget() override;

private:
	FReply OnLoadClicked();
	FReply OnApplyClicked();

	// 적용 버튼 활성 조건: 계획이 있고, 차단되지 않았고, 낡지 않았을 것.
	bool IsApplyEnabled() const;

	// 시트 파일의 경로·타임스탬프와 카탈로그·매핑 에셋 경로 변경으로 낡음을 판정한다.
	void UpdateStaleState();

	// 등급별 목록과 상단 요약을 다시 그린다.
	void RebuildResultPanel();

	// 사람이 읽을 등급 이름
	static FText GradeToText(EDT2FragGrade Grade);

	// 카탈로그의 SourceSheet 컬럼을 집계해 시트별 현황 문자열을 만든다.
	FString BuildSheetStatusLine() const;

	TObjectPtr<UDT2FragToolParams> Params;
	TSharedPtr<IDetailsView> DetailsView;
	TSharedPtr<SVerticalBox> ResultBox;

	FDT2FragPlan CurrentPlan;
	FString SheetSummary;

	FDateTime LoadedSheetTimestamp = FDateTime::MinValue();
	FString LoadedSheetPath;
	FSoftObjectPath LoadedCatalogPath;
	FSoftObjectPath LoadedMappingPath;
	bool bHasPlan = false;
	bool bStale = false;
};

#endif
