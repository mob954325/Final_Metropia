#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaNiagaraFunctionLibrary.generated.h"

class UMetropiaNiagaraSubsystem;
class UNiagaraComponent;
class USceneComponent;

/**
 * @brief 나이아가라 관련 스폰 함수가 모여있는 클래스 입니다.
 * @author 이성호
 * @details MetropiaNiagaraSubsystem을 찾아서 스폰 함수를 호출합니다.
 */
UCLASS()
class METROPIA_API UMetropiaNiagaraFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="Metropia|Niagara", meta=(WorldContext="WorldContextObject"))
	static UMetropiaNiagaraSubsystem* GetMetropiaNiagaraSubsystem(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category="Metropia|Niagara", meta=(WorldContext="WorldContextObject"))
	static UNiagaraComponent* SpawnNiagaraAtLocation(
		const UObject* WorldContextObject,
		FGameplayTag NiagaraTag,
		FVector Location,
		FRotator Rotation = FRotator::ZeroRotator,
		FVector ScaleMultiplier = FVector(1.0f),
		bool bAllowPooling = true
	);

	UFUNCTION(BlueprintCallable, Category="Metropia|Niagara", meta=(WorldContext="WorldContextObject"))
	static UNiagaraComponent* SpawnNiagaraAttached(
		const UObject* WorldContextObject,
		FGameplayTag NiagaraTag,
		USceneComponent* AttachToComponent,
		FName AttachPointName = NAME_None,
		FVector Location = FVector::ZeroVector,
		FRotator Rotation = FRotator::ZeroRotator,
		FVector ScaleMultiplier = FVector(1.0f),
		EAttachLocation::Type LocationType = EAttachLocation::KeepRelativeOffset,
		bool bAllowPooling = true
	);
};
