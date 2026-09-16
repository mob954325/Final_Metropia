/*
* [260915] DT2Frag 에디터 모듈 이동
*/
// @date 2026-09-15

/*
* [260805] DT2Fragment 툴 CSV 파서 테스트 신규 작성
*/

/**
 * @brief	FDT2FragCsvParser::ParseString 검증
 * @date	2026-08-05
 */

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "DT2Frag/DT2FragCsvParser.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDT2FragCsvParserBasicTest,
	"Metropia.DT2Frag.CsvParser.Basic",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDT2FragCsvParserBasicTest::RunTest(const FString& Parameters)
{
	FDT2FragSheet Sheet;
	FString Error;

	// CRLF, 따옴표 안 콤마, 빈 셀을 한 번에 확인한다.
	const FString Csv =
		TEXT("아이디,이름,설명\r\n")
		TEXT("wp_001,보급용권총,\"공격력 10, 탄창 6\"\r\n")
		TEXT("wp_002,날개 총,\r\n");

	TestTrue(TEXT("파싱 성공"), FDT2FragCsvParser::ParseString(Csv, Sheet, Error));
	TestEqual(TEXT("헤더 3개"), Sheet.Headers.Num(), 3);
	TestEqual(TEXT("행 2개"), Sheet.Rows.Num(), 2);
	TestEqual(TEXT("헤더 첫 항목"), Sheet.Headers[0], FString(TEXT("아이디")));

	TestEqual(TEXT("따옴표 안 콤마 보존"),
		Sheet.Rows[0][TEXT("설명")], FString(TEXT("공격력 10, 탄창 6")));
	TestEqual(TEXT("한글 셀"),
		Sheet.Rows[1][TEXT("이름")], FString(TEXT("날개 총")));
	TestEqual(TEXT("빈 셀은 빈 문자열"),
		Sheet.Rows[1][TEXT("설명")], FString());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDT2FragCsvParserErrorTest,
	"Metropia.DT2Frag.CsvParser.Error",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDT2FragCsvParserErrorTest::RunTest(const FString& Parameters)
{
	FDT2FragSheet Sheet;
	FString Error;

	// 헤더만 있고 데이터가 없으면 실패로 본다.
	TestFalse(TEXT("빈 시트는 실패"),
		FDT2FragCsvParser::ParseString(TEXT(""), Sheet, Error));
	TestTrue(TEXT("오류 메시지가 채워짐"), !Error.IsEmpty());

	// 셀 개수가 헤더보다 많으면 실패로 본다.
	Error.Reset();
	const FString Broken =
		TEXT("a,b\n")
		TEXT("1,2,3\n");
	TestFalse(TEXT("셀 개수 초과는 실패"),
		FDT2FragCsvParser::ParseString(Broken, Sheet, Error));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDT2FragCsvParserQuoteAndShortRowTest,
	"Metropia.DT2Frag.CsvParser.QuoteAndShortRow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDT2FragCsvParserQuoteAndShortRowTest::RunTest(const FString& Parameters)
{
	FDT2FragSheet Sheet;
	FString Error;

	// 1행: 이스케이프된 따옴표("" -> ") 를 담은 셀
	// 2행: 셀이 헤더보다 적다. 콤마로 끝나지 않으므로 마지막 컬럼이 아예 없다
	const FString Csv =
		TEXT("아이디,이름,설명\n")
		TEXT("wp_001,\"이름에 \"\"인용\"\" 포함\",설명있음\n")
		TEXT("wp_002,이름만\n");

	TestTrue(TEXT("파싱 성공"), FDT2FragCsvParser::ParseString(Csv, Sheet, Error));
	TestEqual(TEXT("행 2개"), Sheet.Rows.Num(), 2);

	TestEqual(TEXT("이스케이프 따옴표가 하나로 합쳐짐"),
		Sheet.Rows[0][TEXT("이름")], FString(TEXT("이름에 \"인용\" 포함")));

	// 셀이 부족한 행은 남은 컬럼이 빈 문자열로 채워져야 한다.
	TestTrue(TEXT("부족한 컬럼도 키가 존재"), Sheet.Rows[1].Contains(TEXT("설명")));
	TestEqual(TEXT("부족한 컬럼은 빈 문자열"),
		Sheet.Rows[1][TEXT("설명")], FString());
	TestEqual(TEXT("있는 컬럼은 정상"),
		Sheet.Rows[1][TEXT("이름")], FString(TEXT("이름만")));

	return true;
}

#endif
