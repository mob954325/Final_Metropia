#include "BusinessFoodListViewBase.h"

#include "BusinessFoodDragDropOperation.h"
#include "BusinessFoodEntryWidget.h"
#include "CommonListView.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessItemWrapperBase.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Business/Item/Wrapper/BusinessFoodWrapper.h"

void UBusinessFoodListViewBase::NativeConstruct()
{
	Super::NativeConstruct();
	
	// ListView 드래그에 이벤트 추가
	DragDetectHandle = FoodListView->OnItemDragDetected().AddUObject(this, &UBusinessFoodListViewBase::DragDetectedHandler);
	DragCancelledHandle = FoodListView->OnItemDragCancelled().AddUObject(this, &UBusinessFoodListViewBase::DragCancelledHandler);
}

void UBusinessFoodListViewBase::NativeDestruct()
{
	Super::NativeDestruct();
	FoodListView->OnItemDragDetected().Remove(DragDetectHandle);
	FoodListView->OnItemDragCancelled().Remove(DragCancelledHandle);
}

bool UBusinessFoodListViewBase::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent,
                                             UDragDropOperation* InOperation)
{
	if (HandleDropOperation(InOperation))
	{
		return true;
	}

	return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
}

bool UBusinessFoodListViewBase::HandleDropOperation(UDragDropOperation* InOperation)
{
	UBusinessFoodDragDropOperation* FoodDragDropOperation = Cast<UBusinessFoodDragDropOperation>(InOperation);
	if (!IsValid(FoodDragDropOperation))
		return false;
	
	UBusinessItemWrapperBase* WrapperBase = Cast<UBusinessItemWrapperBase>(FoodDragDropOperation->Payload);
	if (!IsValid(WrapperBase))
		return false;
	
	IsDragged = true;
	DragCount = FoodDragDropOperation->DragCount;
	
	// 아이템 추가처리
	AddItem(WrapperBase);
	
	// 이전리스트뷰 성공처리
	if (UListViewBase* SourceListView = WrapperBase->GetOwningListView())
		if (UBusinessFoodListViewBase* SourceViewBase = SourceListView->GetTypedOuter<UBusinessFoodListViewBase>())
			SourceViewBase->DropSuccessHandler();
	
	return true;
}

void UBusinessFoodListViewBase::AddItem(UBusinessItemWrapperBase* ItemWrapper)
{
	if (!IsValid(ItemWrapper))
	{
		UMetropiaBlueprintFunctionLibrary::PrintStringWithClass(this, TEXT("AddItem : ItemWrapper not valid!!"));
		return;
	}
	
	switch (ItemWrapper->ItemCategory)
	{
	case EBusinessItemType::BusinessItemType_Ingredient:
		{
			return AddIngredient(ItemWrapper);
			break;
		}
	case EBusinessItemType::BusinessItemType_Food:
		{
			return AddFood(ItemWrapper);
			break;
		}
	default:
		{
			UMetropiaBlueprintFunctionLibrary::PrintStringWithClass(this, TEXT("AddItem : Item's Category has wrong value!!"));
			break;
		}
	}
}

void UBusinessFoodListViewBase::AddIngredient(UBusinessItemWrapperBase* ItemWrapper)
{
	// 현재 재료는 추가하지않음
	// TODO::음식말고 재료도추가할수 있게 엔트리위젯 범용적이게 만들기
	UE_LOG(LogTemp, Warning, TEXT("UBusinessFoodListViewBase::AddIngredient not support."))
}

void UBusinessFoodListViewBase::AddFood(UBusinessItemWrapperBase* ItemWrapper)
{
	if (!IsValid(ItemWrapper))
	{
		UMetropiaBlueprintFunctionLibrary::PrintStringWithClass(this, TEXT("AddFood : ItemWrapper not valid!!"));
		return;
	}
	
	if (UBusinessFoodWrapper* FoodWrapper = Cast<UBusinessFoodWrapper>(ItemWrapper))
	{
		// 순회검색후 같은아이템 발견시 갯수수정
		const int32 AddCount = IsDragged ? DragCount : FoodWrapper->GetItemCount();
		for (UObject* ListItem : FoodListView->GetListItems())
		{
			if (UBusinessFoodWrapper* ExistingFoodWrapper = Cast<UBusinessFoodWrapper>(ListItem))
			{
				if (ExistingFoodWrapper->GetItemRowName() == FoodWrapper->GetItemRowName())
				{
					ExistingFoodWrapper->SetItemCount(ExistingFoodWrapper->GetItemCount() + AddCount);
					FoodListView->RequestRefresh();
					
					// 엔트리위젯 업데이트
					FoodListView->GetEntryWidgetFromItem<UBusinessFoodEntryWidget>(ExistingFoodWrapper)->UpdateEntry();
					
					// 드래그플래그 초기화
					IsDragged = false;
					return;
				}
			}
		}
		
		// 없을시 딥카피후 추가
		UBusinessItemWrapperBase* CopyWrapper = FoodWrapper->CreateCopy(this);
		CopyWrapper->SetItemCount(AddCount);
		CopyWrapper->SetOwningListView(FoodListView);
		FoodListView->AddItem(CopyWrapper);
		
		// 드래그플래그 초기화
		IsDragged = false;
	}
	else
	{
		UMetropiaBlueprintFunctionLibrary::PrintStringWithClass(this, TEXT("AddFood : ItemWrapper cast Failed!!"));
	}
}

void UBusinessFoodListViewBase::DragDetectedHandler(UObject* Object)
{
	// 드래그당한 아이템의 갯수를 -DragCount 한다.
	if (UBusinessItemWrapperBase* WrapperBase = Cast<UBusinessItemWrapperBase>(Object))
	{
		// DragCount가 ItemCount를 넘어설시 아이템갯수만큼 변경
		// TODO::DragCount는 받았을때 설정된다. 다른걸로 바꿔야함
		// if (WrapperBase->GetItemCount() - DragCount < 0)
		// 	DragCount = WrapperBase->GetItemCount();
		
		DraggingItemObject = WrapperBase;
		WrapperBase->SetItemCount(WrapperBase->GetItemCount() - 1);
		
		// 엔트리위젯 업데이트
		FoodListView->GetEntryWidgetFromItem<UBusinessFoodEntryWidget>(WrapperBase)->UpdateEntry();
	}
	else
		UMetropiaBlueprintFunctionLibrary::PrintStringWithClass(this, TEXT("DragDetectedHandler : WrapperBase cast Failed!!"));
}

void UBusinessFoodListViewBase::DragCancelledHandler(const FDragDropEvent& DragDropEvent)
{
	// 드래그당했던 아이템의 갯수를 돌려놓는다.
	if (DraggingItemObject)
	{
		DraggingItemObject->SetItemCount(DraggingItemObject->GetItemCount() + 1);
		
		// 엔트리위젯 업데이트
		FoodListView->GetEntryWidgetFromItem<UBusinessFoodEntryWidget>(DraggingItemObject)->UpdateEntry();
		DraggingItemObject = nullptr;
	}
	
	// 드래그플래그 취소
	IsDragged = false;
}

void UBusinessFoodListViewBase::DropSuccessHandler()
{
	if (!IsValid(DraggingItemObject))
	{
		UMetropiaBlueprintFunctionLibrary::PrintStringWithClass(this,TEXT("DragAcceptHandler : SourceWrapper not valid!!"));
		return;
	}
	
	// Count가 0 이하인 경우에 ListView에서 제거한다.
	if (DraggingItemObject->GetItemCount() <= 0)
	{
		if (IsValid(FoodListView))
		{
			FoodListView->RemoveItem(DraggingItemObject);
			FoodListView->RequestRefresh();
		}
	}

	DraggingItemObject = nullptr;
	IsDragged = false;
}
