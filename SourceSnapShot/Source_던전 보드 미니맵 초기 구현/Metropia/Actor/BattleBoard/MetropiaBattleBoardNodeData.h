#pragma once

#include "CoreMinimal.h"
#include "MetropiaBattleBoardNodeData.generated.h"

/**
 * @enum 보드 노드 타입
 * @authors 이성호
 */
UENUM(BlueprintType)
enum class EBoardNodeType : uint8
{
	EBN_None			= 0,	// 빈 공간
	EBN_WaterFountain	= 1 << 1,	// 급수대
	EBN_Hunting			= 1 << 2,	// 사냥터
	EBN_Medical			= 1 << 3,	// 의료실
	EBN_Store			= 1 << 4,	// 상점
	EBN_Locked			= 1 << 5,	// 자기장 
};

ENUM_CLASS_FLAGS(EBoardNodeType)

/**
 * @struct MetropiaStationPlatformActor의 기본 데이터 
 * @authors 이성호
 * @brief 런타임에 필요한 데이터 모음
 */
USTRUCT(BlueprintType)
struct FMetropiaBattleBoardNodeData
{
	GENERATED_BODY()
	
	// 현재 노드 타입
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board Node")
	EBoardNodeType NodeType = EBoardNodeType::EBN_None;

	// 해당 StationPlatform을 지칭하는 이름 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, category = "Board Node")
	FString AreaName;
	
	// 해당 슬롯에 플레이어가 있는지 여부 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board Node") // note 임시 데이터임 사용 안하고 있음
	bool IsPlayerIn = false;

	// 해당 슬롯으로 진입할 수 있는지 여부
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board Node") // note 임시 데이터임 사용 안하고 있음
	bool IsMoveable = true;
};
