#include "MetropiaParameterGuage.h"
#include "../../../Common/GuageBar/MetropiaGuageBar.h"
#include "Components/TextBlock.h"
#include "Kismet/KismetSystemLibrary.h"

// 파라미터 텍스트 변경함수
void UMetropiaParameterGuage::SetParameterText(FText& Text)
{
	if (ParameterNameText)
	{
		ParameterNameText->SetText(Text);
	}
	else
	{
		UKismetSystemLibrary::PrintString(GetWorld(), TEXT("UMetropiaParameterGuage::SetParameterText : TextBlock Not Found !!"));
	}
}

// 클램프된 게이지바 최종 적용값 출력
float UMetropiaParameterGuage::SetParamterPercent(float Value)
{
	float changeValue = FMath::Clamp(Value, 0.0f, 1.0f);
	if (IsValid(ParameterGuageBar))
	{
		ParameterGuageBar->SetValue(changeValue);
	}
	
	return changeValue;
}

float UMetropiaParameterGuage::GetParamterPercent()
{
	if (IsValid(ParameterGuageBar))
	{
		return ParameterGuageBar->GetValue();
	}

	return 0.0f;
}
