/*
* [261120] 게임 언어에 맞춰 레벨의 글자 데칼 텍스처를 바꾸는 월드 서브시스템 추가
* @date 2026-11-20
*/

#include "MetropiaLocalizedDecalSubsystem.h"

#include "Components/DecalComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Metropia/Localization/MetropiaLanguageSubsystem.h"
#include "Metropia/Localization/MetropiaLocalizedDecalSet.h"
#include "UObject/UObjectIterator.h"

bool UMetropiaLocalizedDecalSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UMetropiaLocalizedDecalSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GameInstance = InWorld.GetGameInstance();
	UMetropiaLanguageSubsystem* LanguageSubsystem = GameInstance ? GameInstance->GetSubsystem<UMetropiaLanguageSubsystem>() : nullptr;
	if (!LanguageSubsystem)
	{
		return;
	}

	LanguageChangedHandle = LanguageSubsystem->OnLanguageChanged.AddUObject(this, &ThisClass::HandleLanguageChanged);
	LevelAddedHandle = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &ThisClass::HandleLevelAddedToWorld);
	ApplyLanguage(LanguageSubsystem->GetCurrentLanguage());
}

void UMetropiaLocalizedDecalSubsystem::Deinitialize()
{
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (UMetropiaLanguageSubsystem* LanguageSubsystem = GameInstance->GetSubsystem<UMetropiaLanguageSubsystem>())
			{
				LanguageSubsystem->OnLanguageChanged.Remove(LanguageChangedHandle);
			}
		}
	}
	FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);
	OriginalMaterials.Reset();
	Super::Deinitialize();
}

void UMetropiaLocalizedDecalSubsystem::HandleLanguageChanged(const FString& Language)
{
	ApplyLanguage(Language);
}

void UMetropiaLocalizedDecalSubsystem::HandleLevelAddedToWorld(ULevel* Level, UWorld* World)
{
	// 스트리밍으로 늦게 들어온 레벨의 데칼도 같은 언어로 맞춘다.
	if (World == GetWorld() && !AppliedLanguage.IsEmpty())
	{
		ApplyLanguage(AppliedLanguage);
	}
}

void UMetropiaLocalizedDecalSubsystem::ApplyLanguage(const FString& Language)
{
	AppliedLanguage = Language;
	const UMetropiaLocalizedDecalSet* Set = DecalSet.LoadSynchronous();
	const UWorld* World = GetWorld();
	if (!Set || !World)
	{
		return;
	}

	for (TObjectIterator<UDecalComponent> It; It; ++It)
	{
		if (It->GetWorld() == World && !It->IsTemplate())
		{
			ApplyToDecal(*It, *Set, Language);
		}
	}
}

void UMetropiaLocalizedDecalSubsystem::ApplyToDecal(UDecalComponent* Decal, const UMetropiaLocalizedDecalSet& Set, const FString& Language)
{
	const TWeakObjectPtr<UMaterialInterface>* SavedOriginal = OriginalMaterials.Find(Decal);
	UMaterialInterface* Original = SavedOriginal ? SavedOriginal->Get() : Decal->GetDecalMaterial();
	if (!Original)
	{
		return;
	}

	UTexture* SourceTexture = nullptr;
	if (!Original->GetTextureParameterValue(FHashedMaterialParameterInfo(Set.TextureParameterName), SourceTexture) || !SourceTexture)
	{
		return;
	}

	UTexture* LanguageTexture = Set.ResolveTexture(SourceTexture, Language, UMetropiaLanguageSubsystem::NativeLanguage);
	if (!LanguageTexture)
	{
		// 원문 언어거나 표에 없는 텍스처면 원래 머티리얼을 쓴다.
		if (SavedOriginal)
		{
			Decal->SetDecalMaterial(Original);
			OriginalMaterials.Remove(Decal);
		}
		return;
	}

	UMaterialInstanceDynamic* LanguageMaterial = SavedOriginal ? Cast<UMaterialInstanceDynamic>(Decal->GetDecalMaterial()) : nullptr;
	if (!LanguageMaterial)
	{
		LanguageMaterial = UMaterialInstanceDynamic::Create(Original, Decal);
		Decal->SetDecalMaterial(LanguageMaterial);
		OriginalMaterials.Add(Decal, Original);
	}
	LanguageMaterial->SetTextureParameterValue(Set.TextureParameterName, LanguageTexture);
}
