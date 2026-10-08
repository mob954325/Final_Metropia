#include "MetropiaAnimNotify_PlaySocketEffect.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Audio/MetropiaSoundDataAsset.h"
#include "Metropia/Audio/MetropiaSoundSettings.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/Niagara/MetropiaNiagaraDataAsset.h"
#include "Metropia/Niagara/MetropiaNiagaraSettings.h"

bool UMetropiaAnimNotify_PlaySocketEffect::CanPlayNotifyEffect(const UObject* WorldContextObject) const
{
	const UWorld* World = IsValid(WorldContextObject) ? WorldContextObject->GetWorld() : nullptr;
	return IsValid(World) && World->GetNetMode() != NM_DedicatedServer;
}

bool UMetropiaAnimNotify_PlaySocketEffect::FindSoundEntryFromSettings(FName InSoundName, FMetropiaSoundEntry& OutEntry) const
{
	if (InSoundName.IsNone())
	{
		return false;
	}

	const UMetropiaSoundSettings* Settings = GetDefault<UMetropiaSoundSettings>();
	UMetropiaSoundDataAsset* SoundDataAsset = IsValid(Settings) ? Settings->DefaultSoundDataAsset.LoadSynchronous() : nullptr;
	if (!IsValid(SoundDataAsset))
	{
		return false;
	}

	for (const FMetropiaSoundEntry& Entry : SoundDataAsset->SoundEntries)
	{
		if (Entry.SoundId == InSoundName && Entry.Category == EMetropiaSoundCategory::SFX && IsValid(Entry.Sound))
		{
			OutEntry = Entry;
			return true;
		}
	}

	return false;
}

bool UMetropiaAnimNotify_PlaySocketEffect::FindNiagaraEntryFromSettings(const FGameplayTag& InNiagaraTag, FMetropiaNiagaraEntry& OutEntry) const
{
	if (!InNiagaraTag.IsValid())
	{
		return false;
	}

	const UMetropiaNiagaraSettings* Settings = GetDefault<UMetropiaNiagaraSettings>();
	UMetropiaNiagaraDataAsset* NiagaraDataAsset = IsValid(Settings) ? Settings->DefaultNiagaraDataAsset.LoadSynchronous() : nullptr;
	if (!IsValid(NiagaraDataAsset))
	{
		return false;
	}

	for (const FMetropiaNiagaraEntry& Entry : NiagaraDataAsset->NiagaraEntries)
	{
		if (Entry.NiagaraTag == InNiagaraTag && IsValid(Entry.NiagaraSystem))
		{
			OutEntry = Entry;
			return true;
		}
	}

	return false;
}

void UMetropiaAnimNotify_PlaySocketEffect::PlayNotifySFX2D(const UObject* WorldContextObject, FName InSoundName) const
{
	if (InSoundName.IsNone() || !CanPlayNotifyEffect(WorldContextObject))
	{
		return;
	}

	if (UMetropiaSoundFunctionLibrary::GetMetropiaSoundSubsystem(WorldContextObject))
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(WorldContextObject, InSoundName, FVector::ZeroVector);
		return;
	}

	FMetropiaSoundEntry SoundEntry;
	if (!FindSoundEntryFromSettings(InSoundName, SoundEntry))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaAnimNotify_MuzzleFlash::Notify missing sound: %s"), *InSoundName.ToString());
		return;
	}

	UGameplayStatics::PlaySound2D(
		WorldContextObject,
		SoundEntry.Sound,
		SoundEntry.VolumeMultiplier,
		SoundEntry.PitchMultiplier);
}

void UMetropiaAnimNotify_PlaySocketEffect::PlayNotifyNiagara(USceneComponent* AttachToComponent, const FGameplayTag& InNiagaraTag, FVector ScaleMultiplier) const
{
	if (!InNiagaraTag.IsValid() || !IsValid(AttachToComponent) || !CanPlayNotifyEffect(AttachToComponent))
	{
		return;
	}

	if (UMetropiaNiagaraFunctionLibrary::GetMetropiaNiagaraSubsystem(AttachToComponent))
	{
		UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAttached(
			AttachToComponent,
			InNiagaraTag,
			AttachToComponent,
			SocketName,
			LocationOffset,
			RotationOffset,
			ScaleMultiplier);
		return;
	}

	FMetropiaNiagaraEntry NiagaraEntry;
	if (!FindNiagaraEntryFromSettings(InNiagaraTag, NiagaraEntry))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaAnimNotify_MuzzleFlash::Notify missing niagara: %s"), *InNiagaraTag.ToString());
		return;
	}

	UNiagaraFunctionLibrary::SpawnSystemAttached(
		NiagaraEntry.NiagaraSystem,
		AttachToComponent,
		SocketName,
		LocationOffset,
		RotationOffset,
		NiagaraEntry.Scale * ScaleMultiplier,
		EAttachLocation::KeepRelativeOffset,
		NiagaraEntry.bAutoDestroy,
		ENCPoolMethod::None,
		NiagaraEntry.bAutoActivate);
}

void UMetropiaAnimNotify_PlaySocketEffect::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                             const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp)
	{
		return;
	}

	USkeletalMeshComponent* EffectMesh = MeshComp;
	if (AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(MeshComp->GetOwner()))
	{
		if (USkeletalMeshComponent* WeaponMesh = Character->GetWeaponMeshComponent())
		{
			EffectMesh = WeaponMesh;
		}
	}

	PlayNotifySFX2D(EffectMesh, SoundName);

	if (!EffectMesh->DoesSocketExist(SocketName))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaAnimNotify_MuzzleFlash::Notify socket '%s' does not exist on %s."),
			*SocketName.ToString(),
			*EffectMesh->GetName());
		return;
	}

	PlayNotifyNiagara(EffectMesh, NiagaraTag, ScaleMuliplier);
}
