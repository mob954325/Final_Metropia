#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BattleBoardActorWidget.generated.h"

class UTextBlock;
/**
 *	@brief		보드 노드의 아래에 나오는 텍스트 위젯
 *	@author		이창진
 */

UCLASS()
class METROPIA_API UBattleBoardActorWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadWrite, Category = "Components", meta = (BindWidget))
	TObjectPtr<UTextBlock> TextBlock_NodeName;
	
	void SetTextBlockNodeName(const FText& Text);
};
