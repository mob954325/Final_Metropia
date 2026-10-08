#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MetropiaTutorialImageDataAsset.generated.h"

/**
 * @brief 튜토리얼 이미지 모음 데이터 에셋
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaTutorialImageDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TArray<TObjectPtr<UTexture2D>> TutorialImages;
};
