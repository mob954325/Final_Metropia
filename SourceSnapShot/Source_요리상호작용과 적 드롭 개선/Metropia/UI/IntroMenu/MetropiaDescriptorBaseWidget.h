/*
* [260730] 활성화 시 데이터테이블의 모든 이미지를 일괄 프리로드하는 핸들 추가
* @date 2026-07-30
*/

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Data/DescriptionTableRow.h"
#include "Engine/StreamableManager.h"
#include "MetropiaDescriptorBaseWidget.generated.h"

class UMetropiaDescriptorContent;
class UImage;
class UDataTable;
class UCommonActivatableWidget;
class UCommonActivatableWidgetStack;
class UTexture2D;

/**
 * @class : 인트로 설명(컷씬) 시퀀스를 진행하는 베이스 위젯
 * @detail : 데이터테이블의 설명 행을 순서대로 읽어 이미지를 비동기 로드하고, 콘텐츠 위젯을 스택에 쌓아 하나씩 재생한다.
 * @author : 강성근
 */
UCLASS()
class METROPIA_API UMetropiaDescriptorBaseWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
public:
	void CreateDescriptionWidget(
		UCommonActivatableWidget* CreatedWidget,
		const FDescriptionTableRow& DescriptionRow,
		UTexture2D* LoadedTexture = nullptr);
	
	UFUNCTION(BlueprintNativeEvent)
	void OnEndDescriptionWidget();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Data")
	FString ImagePath;
	
protected:
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;

	UFUNCTION(BlueprintCallable, Category="Intro|Image")
	UTexture2D* GetImageTextureByName(const FString& ImageName) const;

	// 꼭 필요해서 Optional은 뺐습니다
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> CommonActivatableWidgetStack;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Data")
	TObjectPtr<UDataTable> DescriptionTable;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Data")
	TSubclassOf<UCommonActivatableWidget> ContentWidgetClass;
	
	UPROPERTY()
	TObjectPtr<UMetropiaDescriptorContent> CutSceneContent;
	
private:
	void CreateNextDescriptionWidget();
	bool CreateLoadedDescriptionWidget(const FDescriptionTableRow& DescriptionRow, UTexture2D* LoadedTexture);
	bool RequestAsyncCreateDescriptionWidget(const FDescriptionTableRow& DescriptionRow);
	void HandleDescriptionImageLoaded(FDescriptionTableRow DescriptionRow, FSoftObjectPath TexturePath, int32 RequestedRowIndex);
	void HandleDescriptionWidgetDeactivated();
	void ClearActiveDescriptionWidget();
	void CancelPendingDescriptionImageLoad();
	FString BuildImageTextureObjectPath(const FString& ImageName) const;

	// @Briefs 데이터테이블 전체 이미지를 미리 로드하고 위젯이 활성인 동안 붙잡아 둔다
	void RequestPreloadDescriptionImages();
	void ReleaseDescriptionImagePreload();
	
	int32 CurrentRowIndex = 0;
	int32 PendingDescriptionRowIndex = INDEX_NONE;
	TArray<FName> DescriptionRowNames;
	TWeakObjectPtr<UCommonActivatableWidget> ActiveDescriptionWidget;
	FDelegateHandle DescriptionWidgetDeactivatedHandle;
	TSharedPtr<FStreamableHandle> DescriptionImageLoadHandle;
	TSharedPtr<FStreamableHandle> DescriptionImagePreloadHandle;
};
