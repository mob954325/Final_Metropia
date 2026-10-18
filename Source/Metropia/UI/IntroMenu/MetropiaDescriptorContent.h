/*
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

class UTextBlock;
class UCanvasPanel;
class UImage;

/**
 * @class : 설명 위젯 한 페이지의 이미지와 텍스트를 담는 콘텐츠 위젯
 * @detail : 이미지 보더와 설명 텍스트 블록을 BindWidget으로 노출해 베이스 위젯이 내용을 채우도록 한다.
 * @note : [261016] Border_Image는 UImage로 바인딩하며 파생 BP의 ScaleBox에서 비율을 유지한다.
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
	TObjectPtr<UTextBlock> TextBlock_Description;
};
