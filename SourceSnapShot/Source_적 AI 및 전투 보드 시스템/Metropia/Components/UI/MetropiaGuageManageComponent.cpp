#include "MetropiaGuageManageComponent.h"
#include "Net/UnrealNetwork.h"

UMetropiaGuageManageComponent::UMetropiaGuageManageComponent()
{
	// 이벤트 기반으로만 갱신할거임
	PrimaryComponentTick.bCanEverTick = false;

	// 값 복제 기본 켜둠
	SetIsReplicatedByDefault(true);
}

// Replicated 함수 작성
void UMetropiaGuageManageComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 변수 추가
	DOREPLIFETIME(UMetropiaGuageManageComponent, MaxValue);
	DOREPLIFETIME(UMetropiaGuageManageComponent, CurrentValue);
}

// 게이지 값 계산
float UMetropiaGuageManageComponent::GetRatio() const
{
	return MaxValue > 0 ? static_cast<float>(CurrentValue) / static_cast<float>(MaxValue) : 0.0f;
}

// 값 증가연산
void UMetropiaGuageManageComponent::AddValue_Implementation(int32 DeltaValue)
{
	if (DeltaValue == 0)
	{
		return;
	}

	const int32 oldValue = CurrentValue;

	CurrentValue = FMath::Clamp(CurrentValue + DeltaValue, 0, MaxValue);
	
	// 변경 감지시 델리게이트 브로드캐스트
	if (oldValue != CurrentValue)
	{
		NotifyCurrentValueChanged();
	}
}

void UMetropiaGuageManageComponent::SetCurrentValue_Implementation(int32 NewValue)
{
	const int32 oldValue = CurrentValue;
	
	// 0과 MaxValue 사이값으로 Clamp
	CurrentValue = FMath::Clamp(NewValue, 0, MaxValue);
	
	// 변경 감지시 델리게이트 브로드캐스트
	if (oldValue != CurrentValue)
	{
		NotifyCurrentValueChanged();
	}
}

void UMetropiaGuageManageComponent::SetMaxValue_Implementation(int32 NewMaxValue)
{
	int32 oldValue = MaxValue;
	
	// 1 이상으로만 설정할수 있게
	MaxValue = FMath::Max(1, NewMaxValue);
	
	// 변경 감지시 델리게이트 브로드캐스트
	if (oldValue != MaxValue)
	{
		NotifyMaxValueChanged();
	}
	
	// 현재 Value값 자르기
	CurrentValue = FMath::Clamp(CurrentValue, 0, MaxValue);
}

void UMetropiaGuageManageComponent::OnRep_CurrentValue()
{
	NotifyCurrentValueChanged();
}

void UMetropiaGuageManageComponent::OnRep_MaxValue()
{
	NotifyMaxValueChanged();
}

void UMetropiaGuageManageComponent::NotifyCurrentValueChanged()
{
	//델리게이트 실행
	OnCurrentValueChanged.Broadcast();
}

void UMetropiaGuageManageComponent::NotifyMaxValueChanged()
{
	//델리게이트 실행
	OnMaxValueChanged.Broadcast();
}
