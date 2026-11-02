/*
* [261102] 사격 중인 어빌리티의 FireSoundId가 있으면 노티파이 SoundName 대신 재생
* @date 2026-11-02
*/
#include "MetropiaAnimNotify_PlaySocketEffect.h"
#include "NiagaraFunctionLibrary.h"
#include "Metropia/Niagara/MetropiaNiagaraSubsystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/AbilitySystem/Ability/MetropiaRangedAttack.h"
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

	UMetropiaNiagaraSubsystem::ExcludeFromOccludedSilhouette(UNiagaraFunctionLibrary::SpawnSystemAttached(
		NiagaraEntry.NiagaraSystem,
		AttachToComponent,
		SocketName,
		LocationOffset,
		RotationOffset,
		NiagaraEntry.Scale * ScaleMultiplier,
		EAttachLocation::KeepRelativeOffset,
		NiagaraEntry.bAutoDestroy,
		NiagaraEntry.GetPoolMethod(),
		NiagaraEntry.bAutoActivate));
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

	// 사격 몽타주는 여러 무기가 같이 쓴다. 지금 쏘고 있는 무기의 어빌리티에 발사음 ID가 있으면 노티파이의 SoundName 대신 쓴다. ( 261102 )
	const UMetropiaRangedAttack* RangedAttack = UMetropiaRangedAttack::FindActiveOnActor(MeshComp->GetOwner());
	const bool bUseAbilitySound = RangedAttack && !RangedAttack->FireSoundId.IsNone();
	PlayNotifySFX2D(EffectMesh, bUseAbilitySound ? RangedAttack->FireSoundId : SoundName);

	if (!EffectMesh->DoesSocketExist(SocketName))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaAnimNotify_MuzzleFlash::Notify socket '%s' does not exist on %s."),
			*SocketName.ToString(),
			*EffectMesh->GetName());
		return;
	}

	// 사격 몽타주는 여러 무기가 같이 쓴다. 지금 쏘고 있는 무기의 어빌리티에 총구 이펙트가 있으면 그것을 쓴다. ( 261001 )
	if (RangedAttack && IsValid(RangedAttack->MuzzleFlashEffect))
	{
		if (CanPlayNotifyEffect(EffectMesh))
		{
			UMetropiaNiagaraSubsystem::ExcludeFromOccludedSilhouette(UNiagaraFunctionLibrary::SpawnSystemAttached(
				RangedAttack->MuzzleFlashEffect,
				EffectMesh,
				SocketName,
				LocationOffset,
				RotationOffset,
				RangedAttack->MuzzleFlashScale * ScaleMuliplier,
				EAttachLocation::KeepRelativeOffset,
				true,
				ENCPoolMethod::AutoRelease, // 총구 화염은 반환값을 쓰지 않는 일회성 이펙트다. ( 261022 )
				true)); // 캐릭터 실루엣 판정에서 뺀다 ( KAN-1050 )
		}
		return;
	}

	PlayNotifyNiagara(EffectMesh, NiagaraTag, ScaleMuliplier);
}
