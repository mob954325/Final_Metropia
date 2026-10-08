#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WorldIconWidget.generated.h"

class UImage;
/**
 * @brief 이미지 설정가능한 위젯
 * @author 이성호
 */
UCLASS()
class METROPIA_API UWorldIconWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Character Icon")
	void SetIcon(UTexture2D* InTexture);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage;
};
