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
class METROPIA_API UDT2FragMappingAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	// 카탈로그의 SourceSheet 컬럼에 기록할 값. 예: "무기 시트"
	UPROPERTY(EditAnywhere, Category = "DT2Frag")
	FString SheetName;

	// 시트에서 RowName 으로 사용할 헤더
	UPROPERTY(EditAnywhere, Category = "DT2Frag")
	FString RowNameHeader;

	UPROPERTY(EditAnywhere, Category = "DT2Frag")
	TArray<FDT2FragMapping> Mappings;
};
