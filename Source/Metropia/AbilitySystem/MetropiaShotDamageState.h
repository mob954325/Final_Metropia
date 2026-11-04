#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

// Shared by a shotgun shot, but duplicate protection is scoped to each pellet.
struct FMetropiaShotDamageState
{
	bool TryRegisterHit(AActor* Target, AActor* Pellet)
	{
		if (!IsValid(Target) || Target->IsActorBeingDestroyed() || !IsValid(Pellet))
		{
			return false;
		}
		TSet<TWeakObjectPtr<AActor>>& HitTargets = HitTargetsByPellet.FindOrAdd(Pellet);
		if (HitTargets.Contains(Target))
		{
			return false;
		}
		HitTargets.Add(Target);
		return true;
	}

private:
	TMap<TWeakObjectPtr<AActor>, TSet<TWeakObjectPtr<AActor>>> HitTargetsByPellet;
};
