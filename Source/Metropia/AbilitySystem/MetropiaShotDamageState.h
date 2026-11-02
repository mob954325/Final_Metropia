#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

// Shared by the projectiles belonging to one shotgun shot.
struct FMetropiaShotDamageState
{
	bool TryRegisterHit(AActor* Target)
	{
		if (!IsValid(Target) || Target->IsActorBeingDestroyed() || HitTargets.Contains(Target))
		{
			return false;
		}
		HitTargets.Add(Target);
		return true;
	}

private:
	TSet<TWeakObjectPtr<AActor>> HitTargets;
};
