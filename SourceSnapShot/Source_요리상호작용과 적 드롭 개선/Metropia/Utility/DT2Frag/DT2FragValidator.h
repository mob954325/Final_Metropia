/*
* [260805] DT2Fragment 툴 매핑 검증기 신규 작성
*/

/**
 * @brief	Load 직후에 도는 게이트 검증. 파일을 건드리기 전에 잘못된 매핑을 잡는다.
 * @date	2026-08-05
 * @note	실행 중에 잡으면 오타 하나가 행 수만큼 실패로 부풀어 진짜 문제가 묻힌다.
 */

#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"

struct FDT2FragReport;
struct FDT2FragSheet;
class UDataTable;
class UDT2FragMappingAsset;

class FDT2FragValidator
{
public:
	// CSV 없이 수행한다. 필드명 존재 / CPF_Transient / FragmentTag 누락 / 목적지 없는 행.
	static void ValidateMapping(const UDT2FragMappingAsset* Mapping,
	                            const UDataTable* Catalog,
	                            FDT2FragReport& InOut);

	// 헤더 지문 대조와 미매핑 컬럼 집계.
	static void ValidateSheet(const UDT2FragMappingAsset* Mapping,
	                          const FDT2FragSheet& Sheet,
	                          FDT2FragReport& InOut);
};

#endif
