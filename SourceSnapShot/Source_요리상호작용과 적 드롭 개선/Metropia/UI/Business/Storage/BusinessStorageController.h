/**
 * @class 경영에 사용되는 창고 데이터 컨트롤러
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Metropia/UI/Business/Data/BusinessItemType.h"
#include "Metropia/UI/Business/Data/BusinessItemDataBase.h"
#include "Metropia/UI/Business/Data/BusinessStorageDataAsset.h"
#include "Metropia/UI/Business/Item/BusinessItem.h"

#include "BusinessStorageController.generated.h"

class UBusinessItemWrapperBase;
class UInv_InventoryComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBusinessItemChangeSignature, FBusinessItem, BusinessItem);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class METROPIA_API UBusinessStorageController : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UBusinessStorageController();

public:
	UFUNCTION(BlueprintCallable, Category="Business|ItemStorageComponent")
	bool AddItem(FName RowName, int32 ItemCount = 1);

	UFUNCTION(BlueprintCallable, Category="Business|ItemStorageComponent")
	bool RemoveItem(FName RowName, int32 ItemCount = 1);

	UFUNCTION(BlueprintPure, Category="Business|ItemStorageComponent")
	bool HasItem(FName RowName) const;

	UFUNCTION(BlueprintPure, Category="Business|ItemStorageComponent")
	int32 GetItemCount(FName RowName) const;

	UFUNCTION(BlueprintPure, Category="Business|ItemStorageComponent")
	void GetStoredItemsByType(EBusinessItemType ItemType, TArray<FBusinessItem>& OutBusinessItems) const;

	UFUNCTION(BlueprintPure, Category="Business|ItemStorageComponent")
	void GetItemTableRowNamesByType(EBusinessItemType ItemType, TArray<FName>& OutRowNames) const;

	UFUNCTION(BlueprintPure, Category="Business|ItemStorageComponent")
	[[nodiscard]] bool FindStoredItem(FName RowName, FBusinessItem& OutBusinessItem) const;

	UFUNCTION(BlueprintCallable, Category="Business|ItemStorageComponent")
	void GetPlayerInventoryItemWrappers(
		UInv_InventoryComponent* PlayerInventoryComponent,
		UObject* WrapperOuter,
		TArray<UBusinessItemWrapperBase*>& OutItemWrappers) const;

	template<typename ItemDataType> requires std::derived_from<ItemDataType, FBusinessItemDataBase>
	[[nodiscard]] bool GetRowData(FName RowName, ItemDataType& OutItemData) const;

	template<typename ItemDataType> requires std::derived_from<ItemDataType, FBusinessItemDataBase>
	[[nodiscard]] bool GetRowDataByType(EBusinessItemType ItemType, FName RowName, ItemDataType& OutItemData) const;

	// 아이템 변경시 실행되는 이벤트
	UPROPERTY(BlueprintAssignable, Category="Business|ItemStorageComponent")
	FBusinessItemChangeSignature OnBusinessItemChanged;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Business|ItemStorageComponent")
	TObjectPtr<UBusinessStorageDataAsset> BusinessStorageDataAsset;

protected:
	virtual void BeginPlay() override;

	// BP에서 설정하는 타입별 사용하는 테이블 목록
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Business|ItemStorageComponent")
	TMap<TEnumAsByte<EBusinessItemType>, TObjectPtr<UDataTable>> ItemTableMap;

private:

	// ItemSubsystem의 아이템을 경영 인벤토리 저장소로 옮긴다.
	void ImportItemsFromItemSubsystem();
	void RebuildItemRowCache();
	bool IsValidItemRequest(FName RowName, int32 ItemCount) const;
	void BroadcastItemChanged(const FBusinessItem& BusinessItem);
	UBusinessItemWrapperBase* CreateBusinessItemWrapper(const FBusinessItem& BusinessItem, UObject* WrapperOuter) const;

	// <RowName, ItemType> 타입명 캐싱
	TMap<FName, EBusinessItemType> ItemTypeCacheMap;

	// <RowName, ItemData> 실존객체
	TMap<FName, FBusinessItem> ItemMap;

	// 테스트용 아이템 추가함수
	void AddAllItemTest(int32 Count);
};

// nodiscard 반환값으로 안정성 향상
template <typename ItemDataType> requires std::derived_from<ItemDataType, FBusinessItemDataBase>
bool UBusinessStorageController::GetRowData(FName RowName, ItemDataType& OutItemData) const
{
	if (const EBusinessItemType* ItemType = ItemTypeCacheMap.Find(RowName))
	{
		return GetRowDataByType<ItemDataType>(*ItemType, RowName, OutItemData);
	}

	OutItemData = ItemDataType();
	return false;
}

template <typename ItemDataType> requires std::derived_from<ItemDataType, FBusinessItemDataBase>
bool UBusinessStorageController::GetRowDataByType(EBusinessItemType ItemType, FName RowName, ItemDataType& OutItemData) const
{
	if (const TObjectPtr<UDataTable>* ItemDataTable = ItemTableMap.Find(TEnumAsByte<EBusinessItemType>(ItemType)))
	{
		if (ItemDataTable->Get())
		{
			if (const ItemDataType* RowData = (*ItemDataTable)->FindRow<ItemDataType>(RowName, TEXT("BusinessStorageController::GetRowDataByType"), true))
			{
				OutItemData = *RowData;
				return true;
			}
		}
	}

	OutItemData = ItemDataType();
	return false;
}
