#include "MetropiaNiagaraSubsystem.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "MetropiaNiagaraDataAsset.h"
#include "MetropiaNiagaraSettings.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

/**
 * @note TAG : 나이아가라 에셋 초기화 지점
 */
void UMetropiaNiagaraSubsystem::Initialize(FSubsystemCollectionBase& Collection) // 게임 실행 시 호출된다.
{
	Super::Initialize(Collection);

	const UMetropiaNiagaraSettings* Settings = GetDefault<UMetropiaNiagaraSettings>();
	if (IsValid(Settings))
	{
		SetNiagaraDataAsset(Settings->DefaultNiagaraDataAsset.LoadSynchronous());
	}
}

void UMetropiaNiagaraSubsystem::Deinitialize()
{
	NiagaraEntryMap.Empty();
	NiagaraDataAsset = nullptr;

	Super::Deinitialize();
}

void UMetropiaNiagaraSubsystem::SetNiagaraDataAsset(UMetropiaNiagaraDataAsset* InNiagaraDataAsset)
{
	NiagaraDataAsset = InNiagaraDataAsset;
	RebuildNiagaraEntryMap();
}

void UMetropiaNiagaraSubsystem::RebuildNiagaraEntryMap()
{
	NiagaraEntryMap.Empty();

	if (!IsValid(NiagaraDataAsset))
	{
		return;
	}

	for (const FMetropiaNiagaraEntry& Entry : NiagaraDataAsset->NiagaraEntries)
	{
		if (!Entry.NiagaraTag.IsValid() || !IsValid(Entry.NiagaraSystem))
		{
			continue;
		}

		NiagaraEntryMap.Add(Entry.NiagaraTag, Entry);
	}
}

const FMetropiaNiagaraEntry* UMetropiaNiagaraSubsystem::FindNiagaraEntryInternal(const FGameplayTag& NiagaraTag) const
{
	if (!NiagaraTag.IsValid())
	{
		return nullptr;
	}

	return NiagaraEntryMap.Find(NiagaraTag);
}

bool UMetropiaNiagaraSubsystem::GetNiagaraEntry(const FGameplayTag& NiagaraTag, FMetropiaNiagaraEntry& OutEntry) const
{
	if (const FMetropiaNiagaraEntry* Entry = FindNiagaraEntryInternal(NiagaraTag))
	{
		OutEntry = *Entry;
		return true;
	}

	return false;
}

UNiagaraComponent* UMetropiaNiagaraSubsystem::SpawnNiagaraAtLocation(
	const FGameplayTag& NiagaraTag,
	FVector Location,
	FRotator Rotation,
	FVector ScaleMultiplier,
	bool bAllowPooling
)
{
	if (!CanSpawnNiagara())
	{
		return nullptr;
	}

	const FMetropiaNiagaraEntry* Entry = FindNiagaraEntryInternal(NiagaraTag);
	if (!Entry || !IsValid(Entry->NiagaraSystem))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaNiagaraSubsystem::SpawnNiagaraAtLocation missing niagara: %s"), *NiagaraTag.ToString());
		return nullptr;
	}

	UNiagaraComponent* Spawned = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),
		Entry->NiagaraSystem,
		Location,
		Rotation,
		Entry->Scale * ScaleMultiplier,
		Entry->bAutoDestroy,
		Entry->bAutoActivate,
		Entry->GetPoolMethod(bAllowPooling)
	);
	ExcludeFromOccludedSilhouette(Spawned);
	return Spawned;
}

UNiagaraComponent* UMetropiaNiagaraSubsystem::SpawnNiagaraAttached(
	const FGameplayTag& NiagaraTag,
	USceneComponent* AttachToComponent,
	FName AttachPointName,
	FVector Location,
	FRotator Rotation,
	FVector ScaleMultiplier,
	EAttachLocation::Type LocationType,
	bool bAllowPooling
)
{
	if (!CanSpawnNiagara() || !IsValid(AttachToComponent))
	{
		return nullptr;
	}

	const FMetropiaNiagaraEntry* Entry = FindNiagaraEntryInternal(NiagaraTag);
	if (!Entry || !IsValid(Entry->NiagaraSystem))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaNiagaraSubsystem::SpawnNiagaraAttached missing niagara: %s"), *NiagaraTag.ToString());
		return nullptr;
	}

	UNiagaraComponent* Spawned = UNiagaraFunctionLibrary::SpawnSystemAttached(
		Entry->NiagaraSystem,
		AttachToComponent,
		AttachPointName,
		Location,
		Rotation,
		Entry->Scale * ScaleMultiplier,
		LocationType,
		Entry->bAutoDestroy,
		Entry->GetPoolMethod(bAllowPooling),
		Entry->bAutoActivate
	);
	ExcludeFromOccludedSilhouette(Spawned);
	return Spawned;
}

bool UMetropiaNiagaraSubsystem::CanSpawnNiagara() const
{
	const UWorld* World = GetWorld();
	return IsValid(World) && World->GetNetMode() != NM_DedicatedServer;
}

void UMetropiaNiagaraSubsystem::ExcludeFromOccludedSilhouette(UNiagaraComponent* Component)
{
	if (!IsValid(Component))
	{
		return;
	}
	Component->SetRenderCustomDepth(true);
	Component->SetCustomDepthStencilValue(SilhouetteExcludedStencilValue);
}
