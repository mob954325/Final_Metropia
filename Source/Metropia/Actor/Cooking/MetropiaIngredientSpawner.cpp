/*
* [261006] 보유 재고 개수 복제 및 아이콘 위젯 개수 표시 추가
* [261016] 완성 음식을 들고 있으면 재고 차감 전에 재료 집기를 막음
*/
#include "MetropiaIngredientSpawner.h"

#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/GameInstance.h"
#include "Net/UnrealNetwork.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/UI/Cooking/MetropiaCookingStockIconWidget.h"

void AMetropiaIngredientSpawner::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMetropiaIngredientSpawner, bOutOfStock);
	DOREPLIFETIME(AMetropiaIngredientSpawner, StockCount);
}

void AMetropiaIngredientSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UMeropiaCookingIngredientStockSubsystem* StockSubsystem =
				GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>())
			{
				StockSubsystem->OnStockChanged.AddUniqueDynamic(this, &ThisClass::HandleStockChanged);
			}
		}
		RefreshStockState();
	}
	else
	{
		if (IngredientType == EMeropiaCookingIngredientType::None)
		{
			bOutOfStock = false;
		}
		ApplyStockVisualState();
		RefreshStockCountWidget();
	}


}

void AMetropiaIngredientSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UMeropiaCookingIngredientStockSubsystem* StockSubsystem =
			GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>())
		{
			StockSubsystem->OnStockChanged.RemoveDynamic(this, &ThisClass::HandleStockChanged);
		}
	}

	Super::EndPlay(EndPlayReason);
}

bool AMetropiaIngredientSpawner::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (IngredientType == EMeropiaCookingIngredientType::None)
	{
		bool isSuccessed = Super::TryWorldInteract_Implementation(Interactor);
		if (isSuccessed)
		{
			UMetropiaSoundFunctionLibrary::PlaySFX(this, InteractSoundID, GetActorLocation());			
		}
	}
	
	UGameInstance* GameInstance = GetGameInstance();	
	UMeropiaCookingIngredientStockSubsystem* StockSubsystem = IsValid(GameInstance)
		? GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>() : nullptr;
	
	if (!HasAuthority() || bOutOfStock || !ItemActorClass)
	{
		return false;
	}

	// 완성 음식을 들고 있으면 재료를 집을 수 없다. 재고를 차감했다 되돌리지 않도록 차감 전에 확인한다.
	const UMeropiaCookingHeldItemComponent* HeldItemComponent = IsValid(Interactor)
		? Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>() : nullptr;
	if (IsValid(HeldItemComponent) && !HeldItemComponent->CanHoldTogetherWithItemClass(ItemActorClass))
	{
		return false;
	}

	if (!IsValid(StockSubsystem) || !StockSubsystem->TryConsumeStock(IngredientType))
	{
		return false;
	}

	if (Super::TryWorldInteract_Implementation(Interactor))
	{
		return true;
	}

	StockSubsystem->AddStock(IngredientType, 1);
	return false;
}

void AMetropiaIngredientSpawner::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
	bIsFocused = bFocused;
	if (bOutOfStock)
	{
		ApplyStockVisualState();
		return;
	}

	Super::SetInteractionFocused_Implementation(Interactor, bFocused);
}

void AMetropiaIngredientSpawner::HandleStockChanged(
	const EMeropiaCookingIngredientType ChangedType, const int32 NewCount)
{
	if (ChangedType == IngredientType)
	{
		RefreshStockState();
	}
}

void AMetropiaIngredientSpawner::RefreshStockState()
{
	if (!HasAuthority())
	{
		return;
	}
	if (IngredientType == EMeropiaCookingIngredientType::None)
	{
		bOutOfStock = false;
		ApplyStockVisualState();
		RefreshStockCountWidget();
		ForceNetUpdate();
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	const UMeropiaCookingIngredientStockSubsystem* StockSubsystem = IsValid(GameInstance) ? GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>() : nullptr;
	const int32 NewStockCount = IsValid(StockSubsystem) ? StockSubsystem->GetStockCount(IngredientType) : 0;
	const bool bNewOutOfStock = NewStockCount <= 0;
	if (bOutOfStock != bNewOutOfStock || StockCount != NewStockCount)
	{
		bOutOfStock = bNewOutOfStock;
		StockCount = NewStockCount;
		ForceNetUpdate();
	}
	ApplyStockVisualState();
	RefreshStockCountWidget();
}

void AMetropiaIngredientSpawner::OnRep_OutOfStock()
{
	ApplyStockVisualState();
}

void AMetropiaIngredientSpawner::OnRep_StockCount()
{
	RefreshStockCountWidget();
}

void AMetropiaIngredientSpawner::RefreshStockCountWidget()
{
	if (!IsValid(ItemIconWidget))
	{
		return;
	}

	UMetropiaCookingStockIconWidget* StockIconWidget =
		Cast<UMetropiaCookingStockIconWidget>(ItemIconWidget->GetUserWidgetObject());
	if (!StockIconWidget)
	{
		return;
	}

	// 재료 타입이 없는 스포너는 재고 개념이 없으므로 개수를 숨긴다.
	StockIconWidget->SetStockCountVisible(IngredientType != EMeropiaCookingIngredientType::None);
	StockIconWidget->SetStockCount(StockCount);
}

void AMetropiaIngredientSpawner::ApplyStockVisualState()
{
	if (!IsValid(SpawnerMesh))
	{
		return;
	}

	if (bOutOfStock)
	{
		SpawnerMesh->SetOverlayMaterial(OutOfStockOverlayMaterial);
	}
	else
	{
		SpawnerMesh->SetOverlayMaterial(bIsFocused ? FocusOverlayMaterial : nullptr);
	}
}

