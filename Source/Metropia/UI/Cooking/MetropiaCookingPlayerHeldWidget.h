#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaCookingPlayerHeldWidget.generated.h"

class UWorldIconWidget;
/**
 * @brief 플레이어가 드는 아이템을 표시하는 위젯
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaCookingPlayerHeldWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void SetIcon(UTexture2D* InTexture, int32 orderIndex);
	void ClearIcon(int32 orderIndex);
	void ClearAllIcons();
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWorldIconWidget> ItemIcon1;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWorldIconWidget> ItemIcon2;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWorldIconWidget> ItemIcon3;
	
protected:
	int MaxCount = 3; // 아이콘 최대 개수
};
