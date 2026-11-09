/*
* [261104] 설명 텍스트 한 글자씩 출력(타자 연출), 출력 중 클릭 시 전체 표시, 클릭 안내 화살표(Optional) 추가
* [261104] 타자 사운드를 에셋 직접 지정에서 SoundId(DA_MetropiaAudio)와 PlayUISound 재생으로 변경
* [261104] TextBlock_Description을 URichTextBlock으로 변경하고 미출력 글자를 투명 스타일 태그로 감싸 레이아웃 고정
* @date 2026-11-04
* [261016] Border_Image를 UImage로 변경하여 ScaleBox에서 원본 비율 유지
* @date 2026-10-16
* [260730] VerticalBox_Description을 CanvasPanel_Description으로 교체
* @date 2026-07-30
*/

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "MetropiaDescriptorContent.generated.h"

class URichTextBlock;
class UCanvasPanel;
class UImage;
class UWidgetAnimation;

/**
 * @class : 설명 위젯 한 페이지의 이미지와 텍스트를 담는 콘텐츠 위젯
 * @detail : 이미지 보더와 설명 텍스트 블록을 BindWidget으로 노출해 베이스 위젯이 내용을 채우도록 한다.
 * @note : [261016] Border_Image는 UImage로 바인딩하며 파생 BP의 ScaleBox에서 비율을 유지한다.
 * @note : [261104] CharacterInterval이 0보다 크면 설명을 한 글자씩 출력한다. 출력이 끝나야 ContinueIcon이 보이고 클릭으로 넘어간다.
 * @note : [261104] 설명은 RichTextBlock이며, 아직 나오지 않은 글자는 HiddenStyleName 스타일(투명, 폰트 동일)로 감싸 전체 줄 폭을 처음부터 유지한다.
 * @author : 강성근
 */
UCLASS()
class METROPIA_API UMetropiaDescriptorContent : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleDefaultsOnly, meta=(BindWidget))
	TObjectPtr<UImage> Border_Image;
	
	UPROPERTY(VisibleDefaultsOnly, meta=(BindWidget))
	TObjectPtr<UCanvasPanel> CanvasPanel_Description;
	
	UPROPERTY(VisibleDefaultsOnly, meta=(BindWidget))
	TObjectPtr<URichTextBlock> TextBlock_Description;

	// 클릭 안내 화살표 2개를 담는 패널. 없어도 동작한다.
	UPROPERTY(BlueprintReadOnly, Category="Metropia|Typewriter", meta=(BindWidgetOptional))
	TObjectPtr<UWidget> ContinueIcon;

	// 글자 출력이 끝난 뒤 반복 재생하는 화살표 점멸 애니메이션. 없어도 동작한다.
	UPROPERTY(Transient, BlueprintReadOnly, Category="Metropia|Typewriter", meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_ContinueBlink;

	// 한 글자가 표시되는 간격(초). 0 이하면 타자 연출 없이 한 번에 표시한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|Typewriter", meta=(ClampMin="0.0", Units="s"))
	float CharacterInterval = 0.f;

	// 아직 나오지 않은 글자에 쓰는 투명 스타일 행 이름. TextBlock_Description의 TextStyleSet(DataTable)에 있어야 하며, 폰트가 본문과 같아야 한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|Typewriter")
	FName HiddenStyleName = TEXT("Hidden");

	// 글자가 나올 때마다 재생하는 UI 사운드 ID(DA_MetropiaAudio). 비우면 재생하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Metropia|Typewriter")
	FName TypingSoundId = TEXT("UI_TextBlip");

	// 설명 텍스트를 설정한다. CharacterInterval이 0보다 크면 한 글자씩 출력을 시작한다.
	void SetDescriptionText(const FText& InText);

	bool IsTyping() const { return bTyping; }

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnDeactivated() override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	// 남은 글자를 모두 표시하고 출력을 끝낸다.
	void CompleteTyping();

	// 클릭 안내 화살표를 표시하고 점멸 애니메이션을 반복 재생한다.
	void ShowContinueIcon();

	// VisibleCharCount까지는 그대로, 나머지는 투명 스타일 태그로 감싸 설명 텍스트에 반영한다.
	void ApplyTypedText();

	// 리치 텍스트 마크업으로 해석되지 않도록 & < >를 이스케이프한다.
	static FString EscapeRichText(const FString& InText);

	FString FullText;
	int32 VisibleCharCount = 0;
	float ElapsedSinceLastChar = 0.f;
	bool bTyping = false;
};
