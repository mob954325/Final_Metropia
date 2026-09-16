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
	EBN_Escape		    = 1 << 5,   // 탈출구 ( 생성 가능성이 있는 )
	EBN_SpawnPlayer	    = 1 << 6,   // 플레이어 스폰 지점
	EBN_SpawnRival		= 1 << 7,	// 라이벌 적 스폰 지점 ( 싱글용 )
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
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board Node")
	bool bIsEscapable = false;
	
	// 해당 플랫폼에 플레이어 스폰을 했는지 여부 ( 스폰한 위치면 true로 변경 )
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Board Node")
	bool bIsAlreadySpawnPlayer = false;
};
