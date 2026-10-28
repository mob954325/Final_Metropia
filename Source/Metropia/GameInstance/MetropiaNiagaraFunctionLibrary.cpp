#include "MetropiaNiagaraFunctionLibrary.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Metropia/Niagara/MetropiaNiagaraSubsystem.h"

UMetropiaNiagaraSubsystem* UMetropiaNiagaraFunctionLibrary::GetMetropiaNiagaraSubsystem(const UObject* WorldContextObject)
{
	if (!IsValid(WorldContextObject))
	{
		return nullptr;
	}

	const UWorld* World = WorldContextObject->GetWorld();
	if (!IsValid(World))
	{
		return nullptr;
	}

	UGameInstance* GameInstance = World->GetGameInstance();
	if (!IsValid(GameInstance))
	{
		return nullptr;
	}

	return GameInstance->GetSubsystem<UMetropiaNiagaraSubsystem>();
}

UNiagaraComponent* UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(
	const UObject* WorldContextObject,
	FGameplayTag NiagaraTag,
	FVector Location,
	FRotator Rotation,
	FVector ScaleMultiplier,
	bool bAllowPooling
)
{
	if (UMetropiaNiagaraSubsystem* NiagaraSubsystem = GetMetropiaNiagaraSubsystem(WorldContextObject))
	{
		return NiagaraSubsystem->SpawnNiagaraAtLocation(NiagaraTag, Location, Rotation, ScaleMultiplier, bAllowPooling);
	}

	return nullptr;
}

UNiagaraComponent* UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAttached(
	const UObject* WorldContextObject,
	FGameplayTag NiagaraTag,
	USceneComponent* AttachToComponent,
	FName AttachPointName,
	FVector Location,
	FRotator Rotation,
	FVector ScaleMultiplier,
	EAttachLocation::Type LocationType,
	bool bAllowPooling
)
{
	if (UMetropiaNiagaraSubsystem* NiagaraSubsystem = GetMetropiaNiagaraSubsystem(WorldContextObject))
	{
		return NiagaraSubsystem->SpawnNiagaraAttached(NiagaraTag, AttachToComponent, AttachPointName, Location, Rotation, ScaleMultiplier, LocationType, bAllowPooling);
	}

	return nullptr;
}
