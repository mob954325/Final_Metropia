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
 *			일회성 이펙트(bAutoDestroy)는 엔진 나이아가라 풀(AutoRelease)로 스폰해 컴포넌트 생성/파괴를 줄인다. ( 261022 )
 *			반환된 컴포넌트를 들고 있다가 나중에 조작하는 호출자는 bAllowPooling=false를 넘긴다.
 *			풀링된 컴포넌트는 스폰한 틱 이후에 만지면 이미 다른 이펙트가 쓰고 있을 수 있다.
 */
UCLASS()
class METROPIA_API UMetropiaNiagaraSubsystem : public UGameInstanceSubsystem 
{
	GENERATED_BODY()

public:
	/**
	 * 이펙트를 "가려진 캐릭터 실루엣"(PP_OccludedCharacterSilhouette) 판정에서 빼낸다. ( 261025 : KAN-1050 )
	 * 총구 화염·스파크는 Masked 머티리얼이라 깊이를 써서, 캐릭터 앞에 그려지면 PP가 "캐릭터가 가려졌다"고 보고 그 모양대로
	 * 실루엣 색(검정)을 칠했다. 이펙트를 커스텀 뎁스에 다른 스텐실 값으로 그리면 그 픽셀은 캐릭터 스텐실(2)이 아니게 되어 칠해지지 않는다.
	 */
	static constexpr int32 SilhouetteExcludedStencilValue = 4;
	static void ExcludeFromOccludedSilhouette(UNiagaraComponent* Component);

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
		FVector ScaleMultiplier = FVector(1.0f),
		bool bAllowPooling = true
	);

	UFUNCTION(BlueprintCallable, Category="Metropia|Niagara")
	UNiagaraComponent* SpawnNiagaraAttached(
		const FGameplayTag& NiagaraTag,
		USceneComponent* AttachToComponent,
		FName AttachPointName = NAME_None,
		FVector Location = FVector::ZeroVector,
		FRotator Rotation = FRotator::ZeroRotator,
		FVector ScaleMultiplier = FVector(1.0f),
		EAttachLocation::Type LocationType = EAttachLocation::KeepRelativeOffset,
		bool bAllowPooling = true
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
