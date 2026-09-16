#include "MetropiaInfluenceGuageWidget.h"

#include "Metropia/UI/Common/GuageBar/MetropiaGuageBar.h"

void UMetropiaInfluenceGuageWidget::SetInfluenceValue(float Value)
{
	float changeValue = FMath::Clamp(Value, 0.0f, 1.0f);
	if (IsValid(GuageBar))
	{
		GuageBar->SetValue(changeValue);
	}
}
