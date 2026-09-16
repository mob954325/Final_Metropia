#include "MetropiaEnemyBaseAnimInstnace.h"

#include "GameFramework/CharacterMovementComponent.h"

void UMetropiaEnemyBaseAnimInstnace::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (AMetropiaEnemyCharacterBase* enemy = Cast<AMetropiaEnemyCharacterBase>(TryGetPawnOwner()))
	{
		Speed = enemy->GetCharacterMovement()->Velocity.Size2D();
		CurrentState = enemy->GetState();
	}
}
