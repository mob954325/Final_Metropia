#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MetropiaInteractionEntryData.generated.h"

/**
 * @details 상호작용 콤보박스위젯의 ListView 엔트리위젯중 모델을 담당하는 클래스입니다.
 * @authors 강성근
 */

// 델리게이트 선언
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEntrySelectedSignature, UMetropiaInteractionEntryData*, SelectedItem);

UCLASS()
class METROPIA_API UMetropiaInteractionEntryData : public UObject
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MetropiaWidget|Interaction|Entry")
	FText EntryDisplayName;
	
	UPROPERTY(BlueprintAssignable, Category="MetropiaWidget|Interaction|Entry")
	FOnEntrySelectedSignature OnEntrySelected;
};
