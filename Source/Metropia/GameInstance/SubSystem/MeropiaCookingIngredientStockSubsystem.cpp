#include "MeropiaCookingIngredientStockSubsystem.h"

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
