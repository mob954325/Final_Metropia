#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaOptionWidget.generated.h"

class UButton;
class UBaseWidget;
class UCheckBox;
class UComboBoxString;

/**
 * @class : 해상도·전체화면을 설정하는 옵션 위젯
 * @detail : 지원 해상도를 콤보박스로 채우고 전체화면 체크박스와 함께, 선택이 바뀌면 게임 유저 설정에 적용한다.
 * @author : 강성근
 */
UCLASS()
class METROPIA_API UMetropiaOptionWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
public:
	virtual void NativeConstruct() override;
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UBaseWidget> ParentWidgetRef;
	
protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UComboBoxString> ComboBoxString_Resolution;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCheckBox> CheckBox_FullScreen;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UUserWidget> Button_Back;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UUserWidget> Button_Lobby;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UUserWidget> Button_Exit;
	
private:
	void InitResolutionComoboBox();
	void InitFullScreenCheckBox();
	bool IsAllowedAspectRatioResolution(const FIntPoint& Resolution) const;
	FString MakeResolutionText(const FIntPoint& Resolution) const;
	bool ParseResolutionText(const FString& Text, FIntPoint& OutResolution) const;
	
	
	UFUNCTION()
	void OnResolutionSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType);
	
	UFUNCTION()
	void OnFullScreenCheckStateChanged(bool bIsChecked);
	
	bool bIsInitializingOption = false;
};
