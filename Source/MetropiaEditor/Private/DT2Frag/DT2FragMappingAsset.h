/*
* [260915] DT2Frag 에디터 모듈 이동
*/
// @date 2026-09-15

/*
* [260914] 단순 카탈로그 전환 및 스키마 불필요 설정 제거
*/
// @date 2026-09-14

/*
* [260805] DT2Fragment 툴 매핑 에셋 신규 작성
*/

/**
 * @brief	시트 1종의 매핑 정의를 담는 에셋. 시트가 7종이면 에셋도 7개다.
 * @date	2026-08-05
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DT2FragTypes.h"

#include "DT2FragMappingAsset.generated.h"

UCLASS()
class METROPIAEDITOR_API UDT2FragMappingAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "DT2Frag", meta = (TitleProperty = "SheetHeader"))
	TArray<FDT2FragMapping> Mappings;
};
