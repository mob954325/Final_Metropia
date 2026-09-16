/*
* [260805] DT2Fragment 툴 CSV 파서 신규 작성
*/

/**
 * @date	2026-08-05
 */

#include "DT2FragCsvParser.h"

#if WITH_EDITOR

#include "Misc/FileHelper.h"
#include "DT2FragLog.h"

void FDT2FragCsvParser::SplitLine(const FString& Line, TArray<FString>& OutCells)
{
	OutCells.Reset();

	FString Current;
	bool bInQuotes = false;

	for (int32 Index = 0; Index < Line.Len(); ++Index)
	{
		const TCHAR Ch = Line[Index];

		if (Ch == TEXT('"'))
		{
			// 따옴표 두 개는 escape 된 따옴표 한 개다.
			if (bInQuotes && Index + 1 < Line.Len() && Line[Index + 1] == TEXT('"'))
			{
				Current.AppendChar(TEXT('"'));
				++Index;
				continue;
			}

			bInQuotes = !bInQuotes;
			continue;
		}

		if (Ch == TEXT(',') && !bInQuotes)
		{
			OutCells.Add(Current);
			Current.Reset();
			continue;
		}

		Current.AppendChar(Ch);
	}

	OutCells.Add(Current);
}

bool FDT2FragCsvParser::ParseString(const FString& Csv, FDT2FragSheet& Out, FString& OutError)
{
	Out.Headers.Reset();
	Out.Rows.Reset();
	OutError.Reset();

	TArray<FString> Lines;
	Csv.ParseIntoArrayLines(Lines, /*InCullEmpty=*/false);

	// 끝의 빈 줄을 걷어낸다.
	while (Lines.Num() > 0 && Lines.Last().TrimStartAndEnd().IsEmpty())
	{
		Lines.Pop();
	}

	if (Lines.Num() < 2)
	{
		OutError = TEXT("CSV에 헤더 줄과 데이터 줄이 모두 필요하다.");
		return false;
	}

	SplitLine(Lines[0], Out.Headers);
	for (FString& Header : Out.Headers)
	{
		Header.TrimStartAndEndInline();
	}

	TArray<FString> Cells;
	for (int32 LineIndex = 1; LineIndex < Lines.Num(); ++LineIndex)
	{
		if (Lines[LineIndex].TrimStartAndEnd().IsEmpty())
		{
			continue;
		}

		SplitLine(Lines[LineIndex], Cells);

		if (Cells.Num() > Out.Headers.Num())
		{
			OutError = FString::Printf(
				TEXT("%d번째 줄의 셀이 헤더보다 많다. 헤더 %d개, 셀 %d개."),
				LineIndex + 1, Out.Headers.Num(), Cells.Num());
			return false;
		}

		TMap<FString, FString>& Row = Out.Rows.AddDefaulted_GetRef();
		for (int32 ColumnIndex = 0; ColumnIndex < Out.Headers.Num(); ++ColumnIndex)
		{
			const FString Value = Cells.IsValidIndex(ColumnIndex)
				? Cells[ColumnIndex].TrimStartAndEnd()
				: FString();
			Row.Add(Out.Headers[ColumnIndex], Value);
		}
	}

	if (Out.Rows.Num() == 0)
	{
		OutError = TEXT("데이터 줄이 없다.");
		return false;
	}

	UE_LOG(LogMetropiaSheetTool, Log, TEXT("시트 파싱 완료. 헤더 %d개 / 행 %d개"),
		Out.Headers.Num(), Out.Rows.Num());
	return true;
}

bool FDT2FragCsvParser::ParseFile(const FString& Path, FDT2FragSheet& Out, FString& OutError)
{
	FString Contents;
	if (!FFileHelper::LoadFileToString(Contents, *Path))
	{
		OutError = FString::Printf(TEXT("CSV 파일을 읽을 수 없다: %s"), *Path);
		return false;
	}

	return ParseString(Contents, Out, OutError);
}

#endif
