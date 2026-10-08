/**
 *@class HP, MP, EXP 같은 수치형 리소스의 공통 기능을 담당한다.
 *@brief 공통 기능은 다음과 같다.
 * 1. 현재값 / 최대값 보관
 * 2. 값 변경 및 클램프
 * 3. 비율 계산
 * 4. 변경 이벤트 브로드캐스트
 *@authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaGuageManageComponent.generated.h"

class UMetropiaGuageManageComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCurrentValueChangedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMaxValueChangedSignature);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class METROPIA_API UMetropiaGuageManageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaGuageManageComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category = "Resource")
	int32 GetCurrentValue() const { return CurrentValue; }

	UFUNCTION(BlueprintPure, Category = "Resource")
	int32 GetMaxValue() const { return MaxValue; }

	UFUNCTION(BlueprintPure, Category = "Resource")
	float GetRatio() const;

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Resource")
	virtual void AddValue(int32 DeltaValue);

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Resource")
	virtual void SetCurrentValue(int32 NewValue);

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Resource")
	virtual void SetMaxValue(int32 NewMaxValue);

	UPROPERTY(BlueprintAssignable, Category = "Resource")
	FOnCurrentValueChangedSignature OnCurrentValueChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Resource")
	FOnMaxValueChangedSignature OnMaxValueChanged;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, ReplicatedUsing = OnRep_MaxValue, Category = "Resource", meta = (ClampMin = "1"))
	int32 MaxValue = 100;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_CurrentValue, Category = "Resource")
	int32 CurrentValue = 100;

protected:
	UFUNCTION()
	void OnRep_CurrentValue();
	UFUNCTION()
	void OnRep_MaxValue();
	
private:
	void NotifyCurrentValueChanged();
	void NotifyMaxValueChanged();
};
