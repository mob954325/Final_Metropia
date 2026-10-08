#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaDungeonPlacementActor.generated.h"

class UArrowComponent;
/**
 * @brief Actual dungeon-world placement for a battle board node.
 *		  Platform actors can be arranged as a schematic map while this actor stays on the playable floor.
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaDungeonPlacementActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaDungeonPlacementActor();

	FVector GetPlacementLocation() const;
	FVector GetSpawnLocation() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootSceneComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UArrowComponent> SpawnArrowComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement")
	float SpawnZOffset = 200.f;
};
