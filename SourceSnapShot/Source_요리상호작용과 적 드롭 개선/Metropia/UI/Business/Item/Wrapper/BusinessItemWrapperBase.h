/**
 * @class 경영 아이템 위젯에서 공통으로 사용하는 아이템 Wrapper Base입니다.
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Metropia/UI/Business/Data/BusinessItemType.h"
#include "UObject/Object.h"
#include "BusinessItemWrapperBase.generated.h"

class UListViewBase;
class UTexture2D;

UCLASS(Abstract)
class METROPIA_API UBusinessItemWrapperBase : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly)
	FName RowName = NAME_None;

	UPROPERTY(BlueprintReadOnly)
	TEnumAsByte<EBusinessItemType> ItemCategory = None;

	// DataTable의 ImageName과 조합해서 Texture2D를 찾을 기본 경로입니다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Business|Item")
	FString ItemIconTextureDirectoryPath = TEXT("/Game/Assets/UI/Inventory/ItemIcon");

	bool IsDepleted() const;
	int32 GetItemCount() const;
	void SetItemCount(int32 InItemCount);
	UTexture2D* GetItemIconTexture() const;
	FString BuildItemIconTextureObjectPath() const;
	void SetItemIconTextureDirectoryPath(const FString& InItemIconTextureDirectoryPath);

	void SetItemRowName(FName InRowName);
	FName GetItemRowName() const;

	void SetItemCategory(EBusinessItemType InItemCategory);
	EBusinessItemType GetItemCategory() const;

	void SetOwningListView(UListViewBase* InOwningListView);
	UListViewBase* GetOwningListView() const;

	virtual FName GetItemDisplayName() const;
	virtual FText GetItemDescription() const;
	virtual FString GetItemImageName() const;
	virtual UBusinessItemWrapperBase* CreateCopy(UObject* Outer) const;

private:
	UPROPERTY(Transient)
	int32 ItemCount = 0;

	UPROPERTY(Transient)
	TWeakObjectPtr<UListViewBase> OwningListView;
};
