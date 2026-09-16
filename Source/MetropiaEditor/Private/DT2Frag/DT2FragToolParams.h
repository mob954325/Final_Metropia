/*
* [260915] DT2Frag 에디터 모듈 이동
*/
// @date 2026-09-15

/*
* [260805] DT2Fragment 툴 입력 파라미터 신규 작성
*/

/**
 * @brief	툴 입력 4개를 담는 그릇. IDetailsView 에 물려 피커를 자동 생성한다.
 * @date	2026-08-05
 * @note	Config 지정자로 마지막 입력이 사용자별 ini 에 저장된다.
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "DT2FragToolParams.generated.h"

class UDataTable;
class UDT2FragMappingAsset;

UCLASS(Config = EditorPerProjectUserSettings)
class METROPIAEDITOR_API UDT2FragToolParams : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Config, Category = "DT2Frag", meta = (FilePathFilter = "csv"))
	FFilePath SheetCsvPath;

	UPROPERTY(EditAnywhere, Config, Category = "DT2Frag")
	TSoftObjectPtr<UDT2FragMappingAsset> Mapping;

	UPROPERTY(EditAnywhere, Config, Category = "DT2Frag")
	TSoftObjectPtr<UDataTable> Catalog;

	UPROPERTY(EditAnywhere, Config, Category = "DT2Frag", meta = (ContentDir))
	FDirectoryPath CreateFolder;
};
