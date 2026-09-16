#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MetropiaEnemyTestGameMode.generated.h"

class AMetropiaEnemyTestManagerActor;
class UMetropiaEnemyTestWidget;
/**
 * 
 */
UCLASS()
class METROPIA_API AMetropiaEnemyTestGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AMetropiaEnemyTestManagerActor* GetEnemyTestManagerActor() const;
	
protected:
	void BeginPlay() override;
	void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Test")
	TSubclassOf<UMetropiaEnemyTestWidget> EnemyTestWidgetClass;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Enemy Test")
	TObjectPtr<UMetropiaEnemyTestWidget> EnemyTestWidget;
	
private:	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Manager", meta = (AllowPrivateAccess = true))
	TObjectPtr<AMetropiaEnemyTestManagerActor> EnemyTestManagerActor;
};
