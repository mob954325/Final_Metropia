// Created By Gorange 2026

#include "MetropiaRecipeCreateWidget.h"

TOptional<FUIInputConfig> UMetropiaRecipeCreateWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(
		ECommonInputMode::Menu,
		EMouseCaptureMode::NoCapture
	);
}
