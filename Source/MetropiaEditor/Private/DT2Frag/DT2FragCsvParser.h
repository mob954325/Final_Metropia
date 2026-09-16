/*
* [260805] DT2Fragment 툴 CSV 파서 신규 작성
*/

/**
 * @brief	기획 시트 CSV 를 헤더/셀 맵으로 읽는다.
 * @date	2026-08-05
 * @note	FDataTableImporterCSV 는 RowStruct 필드명으로만 헤더를 매칭하므로 임의 헤더를 받을 수 없다.
 *			그래서 직접 파싱한다.
 */

#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"

struct FDT2FragSheet
{
	TArray<FString> Headers;
	TArray<TMap<FString, FString>> Rows;
};

class FDT2FragCsvParser
{
public:
	// 문자열을 파싱한다. 테스트는 이 함수를 직접 호출한다.
	static bool ParseString(const FString& Csv, FDT2FragSheet& Out, FString& OutError);

	// 파일을 읽어 ParseString 에 넘긴다. BOM 과 인코딩은 LoadFileToString 이 처리한다.
	static bool ParseFile(const FString& Path, FDT2FragSheet& Out, FString& OutError);

private:
	// 한 줄을 셀 배열로 나눈다. 따옴표로 감싼 셀 안의 콤마를 보존한다.
	static void SplitLine(const FString& Line, TArray<FString>& OutCells);
};

#endif
