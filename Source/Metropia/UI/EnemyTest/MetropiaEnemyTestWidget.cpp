#include "MetropiaEnemyTestWidget.h"

#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/TextBlock.h"
#include "Metropia/Actor/EnemyTest/MetropiaEnemyTestManagerActor.h"

void UMetropiaEnemyTestWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (EnemyTypeComboBox)
	{
		const FString PreviousSelection = EnemyTypeComboBox->GetSelectedOption();
		EnemyTypeComboBox->ClearOptions();
		const UEnum* EnemyTypes = StaticEnum<EMetropiaEnemyTestType>();
		for (int32 Index = 0; Index < EnemyTypes->NumEnums() - 1; ++Index)
		{
			EnemyTypeComboBox->AddOption(EnemyTypes->GetNameStringByIndex(Index));
		}
		EnemyTypeComboBox->SetSelectedOption(EnemyTypeComboBox->FindOptionIndex(PreviousSelection) != INDEX_NONE
			? PreviousSelection : TEXT("Bat"));
	}
	if (SpawnButton)
	{
		SpawnButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSpawnClicked);
	}
	if (DummyRespawnButton)
	{
		DummyRespawnButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleDummyRespawnClicked);
	}
	if (DummyinvincibilityCheckbox)
	{
		DummyinvincibilityCheckbox->OnCheckStateChanged.AddUniqueDynamic(this, &ThisClass::HandleDummyInvincibilityChanged);
	}
	if (RemoveAllButton)
	{
		RemoveAllButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRemoveAllClicked);
	}
	BindManagerEvents();
	RefreshState();
}

void UMetropiaEnemyTestWidget::NativeDestruct()
{
	UnbindManagerEvents();
	if (SpawnButton)
	{
		SpawnButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleSpawnClicked);
	}
	if (DummyRespawnButton)
	{
		DummyRespawnButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleDummyRespawnClicked);
	}
	if (DummyinvincibilityCheckbox)
	{
		DummyinvincibilityCheckbox->OnCheckStateChanged.RemoveDynamic(this, &ThisClass::HandleDummyInvincibilityChanged);
	}
	if (RemoveAllButton)
	{
		RemoveAllButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleRemoveAllClicked);
	}
	Super::NativeDestruct();
}

void UMetropiaEnemyTestWidget::SetEnemyTestManager(AMetropiaEnemyTestManagerActor* Manager)
{
	UnbindManagerEvents();
	EnemyTestManager = Manager;
	BindManagerEvents();
	RefreshState();
}

void UMetropiaEnemyTestWidget::BindManagerEvents()
{
	if (EnemyTestManager.IsValid())
	{
		EnemyTestManager->OnTestStateChanged.AddUniqueDynamic(this, &ThisClass::RefreshState);
		EnemyTestManager->OnEndPlay.AddUniqueDynamic(this, &ThisClass::HandleManagerEndPlay);
	}
}

void UMetropiaEnemyTestWidget::UnbindManagerEvents()
{
	if (EnemyTestManager.IsValid())
	{
		EnemyTestManager->OnTestStateChanged.RemoveDynamic(this, &ThisClass::RefreshState);
		EnemyTestManager->OnEndPlay.RemoveDynamic(this, &ThisClass::HandleManagerEndPlay);
	}
}

void UMetropiaEnemyTestWidget::RefreshState()
{
	TGuardValue<bool> RefreshGuard(bRefreshingState, true);
	const bool bHasManager = EnemyTestManager.IsValid();
	const int32 Count = bHasManager ? EnemyTestManager->GetSpawnedEnemyCount() : 0;
	if (EnemyTypeComboBox)
	{
		EnemyTypeComboBox->SetIsEnabled(bHasManager);
	}
	if (SpawnButton)
	{
		SpawnButton->SetIsEnabled(bHasManager);
	}
	if (DummyRespawnButton)
	{
		DummyRespawnButton->SetIsEnabled(bHasManager);
	}
	if (DummyinvincibilityCheckbox)
	{
		DummyinvincibilityCheckbox->SetIsEnabled(bHasManager);
		DummyinvincibilityCheckbox->SetIsChecked(bHasManager && EnemyTestManager->IsDummyInvincible());
	}
	if (SpawnedEnemyCountText)
	{
		SpawnedEnemyCountText->SetText(FText::Format(
			NSLOCTEXT("EnemyTest", "SpawnedEnemyCount", "Spawned Enemies: {0}"), FText::AsNumber(Count)));
	}
	if (RemoveAllButton)
	{
		RemoveAllButton->SetIsEnabled(bHasManager && Count > 0);
	}
}

void UMetropiaEnemyTestWidget::HandleSpawnClicked()
{
	if (!EnemyTestManager.IsValid() || !EnemyTypeComboBox)
	{
		return;
	}
	const UEnum* EnemyTypes = StaticEnum<EMetropiaEnemyTestType>();
	const int64 Value = EnemyTypes->GetValueByNameString(EnemyTypeComboBox->GetSelectedOption());
	if (Value != INDEX_NONE && Value < EnemyTypes->GetMaxEnumValue())
	{
		EnemyTestManager->SpawnEnemy(static_cast<EMetropiaEnemyTestType>(Value));
	}
}

void UMetropiaEnemyTestWidget::HandleDummyRespawnClicked()
{
	if (EnemyTestManager.IsValid())
	{
		EnemyTestManager->RespawnDummy();
	}
}

void UMetropiaEnemyTestWidget::HandleDummyInvincibilityChanged(bool bIsChecked)
{
	if (!bRefreshingState && EnemyTestManager.IsValid())
	{
		EnemyTestManager->SetDummyInvincible(bIsChecked);
	}
}

void UMetropiaEnemyTestWidget::HandleRemoveAllClicked()
{
	if (EnemyTestManager.IsValid())
	{
		EnemyTestManager->RemoveAllEnemies();
	}
}

void UMetropiaEnemyTestWidget::HandleManagerEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
	SetEnemyTestManager(nullptr);
}

