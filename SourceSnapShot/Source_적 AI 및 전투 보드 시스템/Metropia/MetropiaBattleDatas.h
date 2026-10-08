/**
 * @brief Battle 레벨에서 사용하는 공용 데이터 모음
 * @authors 이성호
 */

#pragma once

#include "CoreMinimal.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardTypeDatas.h"
#include "MetropiaBattleDatas.generated.h"

class AMetropiaBattleBoardPlatformActor;
/** 
 * @struct linetype과 미니맵 노드 엑터 묶음 구조체 
 * @authors 이성호
 */
USTRUCT(BlueprintType)
struct FSubwayLocationData
{
	GENERATED_BODY()
	
	// 라인 타입
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	EStationLineType lineType;
	
	// 역 엑터
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<AMetropiaBattleBoardPlatformActor> nodeActor;
};

/**
 * @brief 소음 시스템에 사용할 타입 
 * @authors 이성호
 */
UENUM(BlueprintType)
enum class ENoiseType : uint8
{
	Move		UMETA(DisplayName = "Move"),
	Craft		UMETA(DisplayName = "Craft"),
	GunShot		UMETA(DisplayName = "GunShot"),
	VaultOpen	UMETA(DisplayName = "VaultOpen"),
	Battle		UMETA(DisplayName = "Battle"),
};

/**
 * @brief 소음 정보 구조체
 * @authors 이성호
 * @details 소음의 타입, 소음이 난 노드 위치 데이터, 범위가 있다.
 */
USTRUCT(BlueprintType)
struct FNoiseInfo
{
	GENERATED_BODY()

	// 소음 타입
	UPROPERTY(BlueprintReadOnly)
	ENoiseType NoiseType;

	// 소음이 난 위치
	UPROPERTY(BlueprintReadOnly)
	FSubwayLocationData NoiseLocation;

	// 소리 범위
	UPROPERTY(BlueprintReadOnly)
	int32 Range;

	// 우선순위 
	// UPROPERTY(BlueprintReadOnly)
	// int32 Priority;
};

/**
 * @brief 전환될 카메라 프로파일
 * @author 이성호
 */
USTRUCT(BlueprintType)
struct FMetropiaCameraProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float TargetArmLength = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FRotator CameraRotation = FRotator(-65.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float FOV = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float BlendSpeed = 5.f;
};