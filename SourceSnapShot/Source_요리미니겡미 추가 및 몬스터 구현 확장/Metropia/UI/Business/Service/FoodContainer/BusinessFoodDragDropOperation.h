/**
* @class 영업 음식컨테이너에 쓰는 DragDrop 오퍼레이션클래스
 * @details OnDrop 함수의 InOperation 매개변수로 들어오는 클래스이다. 보통 데이터를 저장하는데 씀.
 * @authors 강성근
 */
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "Metropia/UI/Business/Data/BusinessItemType.h"
#include "BusinessFoodDragDropOperation.generated.h"

class UBusinessItemWrapperBase;
class UListViewBase;

UCLASS()
class METROPIA_API UBusinessFoodDragDropOperation : public UDragDropOperation
{
	GENERATED_BODY()
	
public:
	UBusinessItemWrapperBase* GetItemWrapperBase();
	
	// // 드래그한 원본 데이터
	// UPROPERTY(BlueprintReadWrite)
	// TObjectPtr<UObject> DraggedItemObject;
	//
	// // 어느 리스트에서 왔는지
	// UPROPERTY(BlueprintReadWrite)
	// TObjectPtr<UListViewBase> SourceListView;
	//
	// // 원래 인덱스
	// UPROPERTY(BlueprintReadWrite)
	// int32 SourceIndex = INDEX_NONE;

	// 몇 개를 드래그했는지
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DragCount = 1;
};
