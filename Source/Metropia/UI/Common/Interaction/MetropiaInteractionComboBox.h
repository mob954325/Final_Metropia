// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "MetropiaInteractionComboBox.generated.h"

class UMetropiaInteractionEntryData;
class UTextBlock;
class UCommonListView;
/**
 * 
 */
UCLASS()
class METROPIA_API UMetropiaInteractionComboBox : public UCommonUserWidget
{
	GENERATED_BODY()
	
public:
	// 리스트뷰 아이템 추가.
	// 사용전 OnEntrySelected 이벤트에 동작함수를 바인딩시켜야한다.
	UMetropiaInteractionEntryData* AddElement(FText& BehaviourText);
	
	// 엔트리모델 객체를 통해 삭제하는 함수
	bool RemoveElement(UMetropiaInteractionEntryData* ElementData);
	
	
protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCommonListView> CommonListView_Elements;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> TextBlocK_ItemName;
};
