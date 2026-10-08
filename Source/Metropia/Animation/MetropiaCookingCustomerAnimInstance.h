#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MetropiaCookingCustomerAnimInstance.generated.h"

class UAnimSequenceBase;
struct FMetropiaCookingCustomerAnimInstanceProxy;

// 손님의 대기·걷기·식사 자세를 블루프린트 애님 그래프 없이 블렌딩한다.
UCLASS()
class METROPIA_API UMetropiaCookingCustomerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	void SetAnimationState(UAnimSequenceBase* Idle, UAnimSequenceBase* Move, UAnimSequenceBase* Eating,
		bool bMoving, bool bEating, float MoveBlendIn, float MoveBlendOut, float EatingBlend);

	UPROPERTY(Transient, BlueprintReadOnly, Category="Cooking|Customer|Animation")
	float MoveBlendAlpha = 0.f;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Cooking|Customer|Animation")
	float EatingBlendAlpha = 0.f;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	friend struct FMetropiaCookingCustomerAnimInstanceProxy;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> MoveAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> EatingAnimation;

	bool bIsMoving = false;
	bool bIsEating = false;
	float MoveBlendInSeconds = 0.15f;
	float MoveBlendOutSeconds = 0.3f;
	float EatingBlendSeconds = 0.15f;
};
