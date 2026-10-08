/*
* [261006] 게임모드에서 DT를 읽고 대상 액터의 상호작용 데이터 컴포넌트를 초기화
* @date 2026-10-06
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaInteractionDataTableRow.h"
#include "MetropiaInteractionDataInitializerComponent.generated.h"

class UDataTable;

UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaInteractionDataInitializerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaInteractionDataInitializerComponent();

	// 게임모드 BeginPlay에서 호출한다. 재호출하면 DT를 다시 읽고 현재 액터에 적용한다.
	UFUNCTION(BlueprintCallable, Category="Interaction|Data")
	bool InitializeInteractions();

	UFUNCTION(BlueprintCallable, Category="Interaction|Data")
	bool ApplyInteractionData(AActor* TargetActor);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction|Data",
		meta=(RequiredAssetDataTags="RowStructure=/Script/Metropia.MetropiaInteractionDataTableRow"))
	TSoftObjectPtr<UDataTable> InteractionDataTable;

private:
	void HandleActorSpawned(AActor* SpawnedActor);
	void StopWatchingActors();

	UPROPERTY(Transient)
	TMap<TSubclassOf<AActor>, FMetropiaInteractionDataTableRow> CachedInteractionRows;

	FDelegateHandle ActorSpawnedHandle;
};
