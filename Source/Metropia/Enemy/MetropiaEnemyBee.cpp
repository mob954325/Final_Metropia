#include "MetropiaEnemyBee.h"

#include "GameFramework/CharacterMovementComponent.h"

AMetropiaEnemyBee::AMetropiaEnemyBee()
{
}

/**
 * @brief 비행 이동 모드로 전환합니다.
 * @details 생성자 시점에는 CharacterMovementComponent 초기화가 완전히 끝나지 않을 수 있어
 *			BeginPlay에서 이동 모드를 설정합니다.
 */
void AMetropiaEnemyBee::BeginPlay()
{
	Super::BeginPlay();

	if (UCharacterMovementComponent* MovementComp = GetCharacterMovement())
	{
		MovementComp->SetMovementMode(MOVE_Flying);
		MovementComp->bOrientRotationToMovement = true;
		MovementComp->GravityScale = 0.f;
	}
}

void AMetropiaEnemyBee::OnResetForReuse()
{
	if (UCharacterMovementComponent* MovementComp = GetCharacterMovement())
	{
		MovementComp->SetMovementMode(MOVE_Flying);
	}
}
