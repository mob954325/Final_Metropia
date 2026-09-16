#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Metropia/UI/Interfaces/WidgetQuitGameInterface.h"
#include "Metropia/UI/Interfaces/WidgetResumeInterface.h"
#include "MetropiaOptionWidget.generated.h"

class UMetropiaOptionButton;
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
class METROPIA_API UMetropiaOptionWidget : public UCommonActivatableWidget,
	public IWidgetResumeInterface, public IWidgetQuitGameInterface
{
	GENERATED_BODY()
	
public:
	virtual void NativeConstruct() override;
	
	virtual void ResumeWidget_Implementation() override;
	virtual void QuitGame_Implementation() override;
	
	void SetLobbyButtonVisibility(const ESlateVisibility& InVisibility);
	void SetExitButtonVisibility(const ESlateVisibility& InVisibility);
	
protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UComboBoxString> ComboBoxString_Resolution;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCheckBox> CheckBox_FullScreen;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaOptionButton> Widget_Back;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaOptionButton> Widget_Lobby;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UMetropiaOptionButton> Widget_Exit;
	
private:
	virtual void NativeOnDeactivated() override;
	
	void InitResolutionComoboBox();
	void InitFullScreenCheckBox();
	bool IsAllowedAspectRatioResolution(const FIntPoint& Resolution) const;
	FString MakeResolutionText(const FIntPoint& Resolution) const;
	bool ParseResolutionText(const FString& Text, FIntPoint& OutResolution) const;
	
	UFUNCTION()
	void OnResolutionSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType);
	
	UFUNCTION()
	void OnFullScreenCheckStateChanged(bool bIsChecked);
	
	// 로비화면돌아가기 버튼
	UFUNCTION()
	void HandleLobbyButtonClicked();
	
	bool bIsInitializingOption = false;
};
