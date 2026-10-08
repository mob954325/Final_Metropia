#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "GameplayTagContainer.h"
#include "MetropiaNiagaraTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaNiagaraSubsystem.generated.h"

class UMetropiaNiagaraDataAsset;
class UNiagaraComponent;
class USceneComponent;

/**
 * @brief 나이아가라를 GameplayTag로 관리하는 서브시스템
 * @author 이성호
 * @details MetropiaNiagaraSettings에서 지정한 데이터 에셋을 초기화하여 태그로 나이아가라를 스폰할 수 있게 하는 서브시스템.
 *			이펙트는 GameplayTag로 호출한다.
 */
UCLASS()
class METROPIA_API UMetropiaNiagaraSubsystem : public UGameInstanceSubsystem 
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category="Metropia|Niagara")
	void SetNiagaraDataAsset(UMetropiaNiagaraDataAsset* InNiagaraDataAsset);

	UFUNCTION(BlueprintCallable, Category="Metropia|Niagara")
	bool GetNiagaraEntry(const FGameplayTag& NiagaraTag, FMetropiaNiagaraEntry& OutEntry) const;

	UFUNCTION(BlueprintCallable, Category="Metropia|Niagara")
	UNiagaraComponent* SpawnNiagaraAtLocation(
		const FGameplayTag& NiagaraTag,
		FVector Location,
		FRotator Rotation = FRotator::ZeroRotator,
		FVector ScaleMultiplier = FVector(1.0f)
	);

	UFUNCTION(BlueprintCallable, Category="Metropia|Niagara")
	UNiagaraComponent* SpawnNiagaraAttached(
		const FGameplayTag& NiagaraTag,
		USceneComponent* AttachToComponent,
		FName AttachPointName = NAME_None,
		FVector Location = FVector::ZeroVector,
		FRotator Rotation = FRotator::ZeroRotator,
		FVector ScaleMultiplier = FVector(1.0f),
		EAttachLocation::Type LocationType = EAttachLocation::KeepRelativeOffset
	);

private:
	void RebuildNiagaraEntryMap();
	const FMetropiaNiagaraEntry* FindNiagaraEntryInternal(const FGameplayTag& NiagaraTag) const;
	bool CanSpawnNiagara() const;

	// Settings에서 지정한 나이아가라 데이터 에셋
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaNiagaraDataAsset> NiagaraDataAsset;

	// NiagaraTag를 키로 매핑한 나이아가라 엔트리
	UPROPERTY(Transient)
	TMap<FGameplayTag, FMetropiaNiagaraEntry> NiagaraEntryMap;
};
