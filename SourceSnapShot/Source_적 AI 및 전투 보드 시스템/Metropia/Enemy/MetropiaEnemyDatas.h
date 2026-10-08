#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyDatas.generated.h"

/**
 * @brief 적 상태 모음
 * @authors 이성호
 * @details 대기, 추적, 공격등 상태를 정의함.
 */
UENUM(BlueprintType)
enum class EEnemyState : uint8
{
	Idle			= 0 UMETA(DisplayName = "Idle"),
	Chase			= 1 UMETA(DisplayName = "Chase"),
	Attack			= 2 UMETA(DisplayName = "Attack"),
	Dead			= 3 UMETA(DisplayName = "Dead"),
	Hurt			= 4 UMETA(DisplayName = "Hurt"),
	Recover         = 5 UMETA(DisplayName = "Recover")
};

/**
 * @brief 적 소음 반응 상태 
 * @authors 이성호
 * @details 대기, 패트롤, 전투, 추적, 조사의 역할을 가지고 노드 이동관련 상태를 정의한다.
 *			[20260709] 노드 이동 제거로 더 이상 사용하지 않음.
 */
UENUM(BlueprintType)
enum class ENodeMoveState : uint8
{
	Idle			= 0 UMETA(DisplayName = "Idle"),			// 아이템 수집등 기본 상태 
	Patrol			= 1 UMETA(DisplayName = "Patrol"),			// 노드 주변을 돌아다니는 상태 
	Encounter		= 2 UMETA(DisplayName = "Encounter"),		// 플레이어어와 교전 중인 상태 
	Chase			= 3 UMETA(DisplayName = "Chase"),			// 플레이어 추적 상태 
	Investigate		= 4 UMETA(DisplayName = "Investigate"),		// 플레이어 찾는 상태 
};

/**
 * @brief 적 기본 데이터 
 * @authors 이성호
 */
USTRUCT(BlueprintType)
struct FEnemyStats
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="AI")
	float SightRadius = 1200.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="AI")
	float LoseSightRadius = 1500.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="AI")
	float VisionAngle = 120.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="AI")
	float AttackRange = 180.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="AI")
	float AttackCooldown = 1.2f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="AI")
	float IdleMoveSpeed = 80.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="AI")
	float ChaseMoveSpeed = 100.f;
};