#pragma once

#include "CoreMinimal.h"
#include "KettleIngredientEntry.generated.h"

class UBusinessIngredientWrapper;
class UUserWidget;

/**
 * @class : 주전자에 드롭된 재료 한 건의 정보를 담는 구조체
 * @detail : 재료 래퍼와 드롭된 로컬 좌표, 생성된 위젯 참조를 함께 보관한다.
 * @author : 강성근
 */
USTRUCT(BlueprintType)
struct FKettleIngredientEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UBusinessIngredientWrapper> IngredientWrapper = nullptr;
	
	UPROPERTY(BlueprintReadOnly)
	FVector2D DropLocalPosition = FVector2D::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UUserWidget> DroppedWidget = nullptr;
};
