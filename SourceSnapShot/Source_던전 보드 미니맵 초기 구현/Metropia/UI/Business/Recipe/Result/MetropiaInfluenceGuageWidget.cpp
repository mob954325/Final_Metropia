#include "MetropiaInfluenceGuageWidget.h"

#include "Components/ProgressBar.h"
#include "Metropia/UI/Common/MetropiaGuageBar.h"

void UMetropiaInfluenceGuageWidget::SetInfluenceValue(float Value)
{
	float changeValue = FMath::Clamp(Value, 0.0f, 1.0f);
	GuageBar->GuageBar->SetPercent(changeValue);
}
