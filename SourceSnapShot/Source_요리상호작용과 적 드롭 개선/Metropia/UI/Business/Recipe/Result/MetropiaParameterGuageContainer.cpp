#include "MetropiaParameterGuageContainer.h"

#include "MetropiaInfluenceGuageWidget.h"
#include "Metropia/UI/Business/Recipe/Parameter/MetropiaParameterGuage.h"

void UMetropiaParameterGuageContainer::NativePreConstruct()
{
	Super::NativePreConstruct();
	
	SetUpParameters();
}

// 클램프된 현재 레벨의 값을 출력
int32 UMetropiaParameterGuageContainer::SetInfluenceLevel(int32 SetLevel)
{
	CurrentInfluenceLevel = FMath::Clamp(SetLevel, MinInfluenceLevel, MaxInfluenceLevel);
	
	// 게이지바 변경
	float influenceValue = static_cast<float>(CurrentInfluenceLevel) / static_cast<float>(MaxInfluenceLevel);
	InfluenceGuage->SetInfluenceValue(influenceValue);
	
	return CurrentInfluenceLevel;
}

int32 UMetropiaParameterGuageContainer::GetInfluenceLevel()
{
	return CurrentInfluenceLevel;
}

int32 UMetropiaParameterGuageContainer::GetMaxInfluenceLevel()
{
	return MaxInfluenceLevel;
}

// 파라미터 이름으로 찾아서 Percent변경
bool UMetropiaParameterGuageContainer::SetParameterPercent(const FString& Name, float Value)
{
	if (const auto* guage = ParameterMap.Find(Name))
	{
		(*guage)->SetParamterPercent(Value);
		return true;
	}
	
	return false;
}

float UMetropiaParameterGuageContainer::GetParameterPercent(const FString& Name, bool Check)
{
	if (const auto& guage = ParameterMap.Find(Name))
	{
		Check = true;
		return (*guage)->GetParamterPercent();
	}
	
	Check = false;
	return 0.0f;
}

// 파라미터 게이지들 셋팅하는 함수입니다.
void UMetropiaParameterGuageContainer::SetUpParameters()
{
	FText tasteName = FText::FromString(TasteParameterName);
	FText nutrientName = FText::FromString(NutrientParameterName);
	
	ParameterGuage_Taste->SetParameterText(tasteName);
	ParameterGuage_Nutriant->SetParameterText(nutrientName);
	
	// 이름검색 맵에 추가
	ParameterMap.Add(TasteParameterName, ParameterGuage_Taste);
	ParameterMap.Add(NutrientParameterName, ParameterGuage_Nutriant);
}
