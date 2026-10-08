// Fill out your copyright notice in the Description page of Project Settings.


#include "BattleBoardActorWidget.h"

#include "Components/TextBlock.h"

void UBattleBoardActorWidget::SetTextBlockNodeName(const FText& Text)
{
	TextBlock_NodeName->SetText(Text);
}
