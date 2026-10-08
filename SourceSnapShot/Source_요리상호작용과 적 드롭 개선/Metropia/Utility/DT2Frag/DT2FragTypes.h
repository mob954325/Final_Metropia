/*
* [260805] DT2Fragment 툴 데이터 타입 신규 작성
*/

/**
 * @brief	DT2Fragment 툴이 주고받는 매핑 / 액션 / 계획 / 결과 타입
 * @date	2026-08-05
 * @note	UHT 제약으로 이 파일은 WITH_EDITOR 로 감싸지 않는다.
 */

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

#include "DT2FragTypes.generated.h"

// 결과 항목의 등급. 결과창이 이 값으로 목록을 나눈다.
UENUM()
enum class EDT2FragGrade : uint8
{
	Success,        // 값이 바뀌어 저장됨
	FragmentAdded,  // Fragment 를 새로 부착함
	Created,        // BP + Row 를 새로 만듦
	Failed,         // 오류
	Warning,        // ItemId 불일치 / 값이 있던 필드를 빈 값으로 덮어씀
	LinkMissing,    // ItemActorClass 가 비어 있음
	Unmapped,       // 시트에 있으나 매핑되지 않은 컬럼
	Skipped
};

// 적용 단계에서 수행할 단위 동작.
UENUM()
enum class EDT2FragActionType : uint8
{
	CreateBlueprint,
	AddRow,
	LinkActorClass,
	AddFragment,
	InjectProperty
};

/**
 * @brief	시트 헤더 하나가 어디로 가는지를 정의하는 3자 매핑
 * @details	SheetHeader 가 유일한 원본이고, CatalogField 와 FragmentStruct 는 각각 독립적인 목적지다.
 *			어느 한쪽이 비어 있으면 그 목적지는 건너뛴다.
 */
USTRUCT()
struct FDT2FragMapping
{
	GENERATED_BODY()

	// 시트 헤더 문자열. 한글 등 임의 문자열을 허용한다.
	UPROPERTY(EditAnywhere, Category = "DT2Frag")
	FString SheetHeader;

	// 카탈로그 Row 의 필드명. None 이면 카탈로그를 갱신하지 않는다.
	UPROPERTY(EditAnywhere, Category = "DT2Frag")
	FName CatalogField;

	// 타겟 Fragment. None 이면 Fragment 를 건드리지 않는다.
	UPROPERTY(EditAnywhere, Category = "DT2Frag", meta = (MetaStruct = "/Script/Inventory.Inv_ItemFragment"))
	TObjectPtr<UScriptStruct> FragmentStruct;

	// FragmentStruct 를 지정하면 반드시 채워야 한다. 같은 struct 를 역할별로 구분하는 키다.
	UPROPERTY(EditAnywhere, Category = "DT2Frag", meta = (Categories = "FragmentTags"))
	FGameplayTag FragmentTag;

	// 값 하나를 여러 필드에 넣을 수 있다.
	UPROPERTY(EditAnywhere, Category = "DT2Frag")
	TArray<FName> TargetProperties;

	// 이 행을 적용할 DataType. 비우면 전체 적용.
	UPROPERTY(EditAnywhere, Category = "DT2Frag")
	TArray<FName> DataTypeFilter;

	// 시트 셀이 기본값이어도 덮어쓴다. 행별 예외가 필요할 때만 true.
	UPROPERTY(EditAnywhere, Category = "DT2Frag")
	bool bSkipWhenSourceIsDefault = false;
};

// Planner 가 만들고 Applier 가 실행하는 단위 동작.
USTRUCT()
struct FDT2FragAction
{
	GENERATED_BODY()

	UPROPERTY()
	EDT2FragActionType Type = EDT2FragActionType::InjectProperty;

	// 대상 식별 키. Applier 가 이 값으로 BP 를 해석한다.
	UPROPERTY()
	FName RowName;

	UPROPERTY()
	TObjectPtr<UScriptStruct> FragmentStruct;

	UPROPERTY()
	FGameplayTag FragmentTag;

	UPROPERTY()
	FName PropertyName;

	// 문자열 그대로 담는다. ImportText_Direct 가 타입 변환을 맡는다.
	UPROPERTY()
	FString NewValue;

	// 리포트 표시용. 실행에는 쓰지 않는다.
	UPROPERTY()
	FString OldValueDisplay;

	// true 면 카탈로그 Row, false 면 Fragment 가 대상이다.
	UPROPERTY()
	bool bTargetIsCatalogRow = false;
};

USTRUCT()
struct FDT2FragResultEntry
{
	GENERATED_BODY()

	UPROPERTY()
	EDT2FragGrade Grade = EDT2FragGrade::Skipped;

	UPROPERTY()
	FName RowName;

	// BP 이름 / 컬럼명 등 대상 식별자
	UPROPERTY()
	FString Target;

	// 사람이 읽을 내용. 예: "AttackPower: 10 -> 12"
	UPROPERTY()
	FString Detail;
};

USTRUCT()
struct FDT2FragReport
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FDT2FragResultEntry> Entries;

	// 게이트 검증에서 중단되었는지 여부
	UPROPERTY()
	bool bAborted = false;

	int32 CountOf(EDT2FragGrade Grade) const
	{
		int32 Count = 0;
		for (const FDT2FragResultEntry& Entry : Entries)
		{
			if (Entry.Grade == Grade)
			{
				++Count;
			}
		}
		return Count;
	}

	void Add(EDT2FragGrade Grade, FName RowName, const FString& Target, const FString& Detail)
	{
		FDT2FragResultEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Grade = Grade;
		Entry.RowName = RowName;
		Entry.Target = Target;
		Entry.Detail = Detail;
	}
};

// 분석 결과. 사용자가 이것을 확인한 뒤 적용을 누른다.
USTRUCT()
struct FDT2FragPlan
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FDT2FragAction> Actions;

	UPROPERTY()
	FDT2FragReport Report;

	// true 면 적용 버튼을 비활성화한다.
	UPROPERTY()
	bool bBlocked = false;
};
