#include "MeropiaCookingIngredientStockSubsystem.h"

#include "Engine/GameInstance.h"
#include "MetropiaGameProgressSubsystem.h"
#include "Subsystems/SubsystemCollection.h"

void UMeropiaCookingIngredientStockSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UMetropiaGameProgressSubsystem* Progress = Collection.InitializeDependency<UMetropiaGameProgressSubsystem>())
	{
		Progress->OnProgressReset.AddUObject(this, &ThisClass::HandleProgressReset);
	}
}

void UMeropiaCookingIngredientStockSubsystem::Deinitialize()
{
	if (UGameInstance* OwningGameInstance = GetGameInstance())
	{
		if (UMetropiaGameProgressSubsystem* Progress = OwningGameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>())
		{
			Progress->OnProgressReset.RemoveAll(this);
		}
	}

	Super::Deinitialize();
}

void UMeropiaCookingIngredientStockSubsystem::ResetStock()
{
	bLastBattleSucceeded = false;

	const TPair<EMeropiaCookingIngredientType, int32*> Stocks[] = {
		{EMeropiaCookingIngredientType::Vegetable, &VegetableCount},
		{EMeropiaCookingIngredientType::Meat, &MeatCount},
		{EMeropiaCookingIngredientType::Ectoplasm, &EctoplasmCount},
	};
	for (const TPair<EMeropiaCookingIngredientType, int32*>& Stock : Stocks)
	{
		if (*Stock.Value != 0)
		{
			*Stock.Value = 0;
			OnStockChanged.Broadcast(Stock.Key, 0);
		}
	}
}

int32 UMeropiaCookingIngredientStockSubsystem::GetStockCount(
	const EMeropiaCookingIngredientType IngredientType) const
{
	switch (IngredientType)
	{
	case EMeropiaCookingIngredientType::Vegetable:
		return VegetableCount;
	case EMeropiaCookingIngredientType::Meat:
		return MeatCount;
	case EMeropiaCookingIngredientType::Ectoplasm:
		return EctoplasmCount;
	default:
		return 0;
	}
}

bool UMeropiaCookingIngredientStockSubsystem::HasStockForAll(
	const TMap<EMeropiaCookingIngredientType, int32>& Required) const
{
	for (const TPair<EMeropiaCookingIngredientType, int32>& Pair : Required)
	{
		if (Pair.Value > 0 && GetStockCount(Pair.Key) < Pair.Value)
		{
			return false;
		}
	}
	return true;
}

void UMeropiaCookingIngredientStockSubsystem::AddStock(
	const EMeropiaCookingIngredientType IngredientType, const int32 Count)
{
	if (Count <= 0)
	{
		return;
	}

	int32* Stock = nullptr;
	switch (IngredientType)
	{
	case EMeropiaCookingIngredientType::Vegetable:
		Stock = &VegetableCount;
		break;
	case EMeropiaCookingIngredientType::Meat:
		Stock = &MeatCount;
		break;
	case EMeropiaCookingIngredientType::Ectoplasm:
		Stock = &EctoplasmCount;
		break;
	default:
		return;
	}

	*Stock = static_cast<int32>(FMath::Min(static_cast<int64>(*Stock) + Count,
		static_cast<int64>(MAX_int32)));
	OnStockChanged.Broadcast(IngredientType, *Stock);
}

bool UMeropiaCookingIngredientStockSubsystem::TryConsumeStock(
	const EMeropiaCookingIngredientType IngredientType, const int32 Count)
{
	if (Count <= 0)
	{
		return false;
	}

	int32* Stock = nullptr;
	switch (IngredientType)
	{
	case EMeropiaCookingIngredientType::Vegetable:
		Stock = &VegetableCount;
		break;
	case EMeropiaCookingIngredientType::Meat:
		Stock = &MeatCount;
		break;
	case EMeropiaCookingIngredientType::Ectoplasm:
		Stock = &EctoplasmCount;
		break;
	default:
		return false;
	}

	if (*Stock < Count)
	{
		return false;
	}

	*Stock -= Count;
	OnStockChanged.Broadcast(IngredientType, *Stock);
	return true;
}
