#include "MetropiaMimicAnimInstnace.h"

#include "MetropiaEnemyMimicChest.h"

void UMetropiaMimicAnimInstnace::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	
	if (AMetropiaEnemyMimicChest* mimic = Cast<AMetropiaEnemyMimicChest>(TryGetPawnOwner()))
	{
		bIsAwake = mimic->IsWake();
	}
}
