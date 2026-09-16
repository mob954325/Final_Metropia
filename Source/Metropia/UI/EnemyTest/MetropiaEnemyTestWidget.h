#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaEnemyTestWidget.generated.h"

class UButton;
class UCheckBox;
class UComboBoxString;
class UTextBlock;
class AMetropiaEnemyTestManagerActor;
/**
 * 
 */
UCLASS()
class METROPIA_API UMetropiaEnemyTestWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:	
	UFUNCTION(BlueprintCallable, Category = "Enemy Test")
	void SetEnemyTestManager(AMetropiaEnemyTestManagerActor* Manager);

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UComboBoxString> EnemyTypeComboBox;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> DummyRespawnButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> SpawnButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCheckBox> DummyinvincibilityCheckbox;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> SpawnedEnemyCountText;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> RemoveAllButton;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BindManagerEvents();
	void UnbindManagerEvents();

	UFUNCTION()
	void RefreshState();
	UFUNCTION()
	void HandleSpawnClicked();
	UFUNCTION()
	void HandleDummyRespawnClicked();
	UFUNCTION()
	void HandleDummyInvincibilityChanged(bool bIsChecked);
	UFUNCTION()
	void HandleRemoveAllClicked();
	UFUNCTION()
	void HandleManagerEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);

	UPROPERTY(Transient)
	TWeakObjectPtr<AMetropiaEnemyTestManagerActor> EnemyTestManager;

	bool bRefreshingState = false;
};
