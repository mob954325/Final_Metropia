/*
* [261030] 반응 재생 배율(PlayReaction의 PlayRate) 추가
* @date 2026-10-30
*/

/*
* [261029] 서빙 결과 반응을 1회 재생하는 반응 레이어(PlayReaction/StopReaction)를 식사 레이어 위에 추가
* @date 2026-10-29
*/

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MetropiaCookingCustomerAnimInstance.generated.h"

class UAnimSequenceBase;
struct FMetropiaCookingCustomerAnimInstanceProxy;

// 손님의 대기·걷기·식사·반응 자세를 블루프린트 애님 그래프 없이 블렌딩한다.
UCLASS()
class METROPIA_API UMetropiaCookingCustomerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	void SetAnimationState(UAnimSequenceBase* Idle, UAnimSequenceBase* Move, UAnimSequenceBase* Eating,
		bool bMoving, bool bEating, float MoveBlendIn, float MoveBlendOut, float EatingBlend);

	// 반응 애님을 처음부터 한 번 재생한다. 호출할 때마다 처음부터 다시 시작한다.
	// Reaction이 비어 있으면 재생하지 않고 false를 반환한다.
	// PlayRate는 에셋의 RateScale에 곱해지는 재생 배율이다.
	bool PlayReaction(UAnimSequenceBase* Reaction, float BlendSeconds, float PlayRate = 1.f);

	// 반응 레이어를 BlendSeconds(PlayReaction에서 받은 값)에 걸쳐 걷어 낸다.
	void StopReaction();

	bool IsReacting() const { return bIsReacting; }

	UPROPERTY(Transient, BlueprintReadOnly, Category="Cooking|Customer|Animation")
	float MoveBlendAlpha = 0.f;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Cooking|Customer|Animation")
	float EatingBlendAlpha = 0.f;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Cooking|Customer|Animation")
	float ReactionBlendAlpha = 0.f;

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

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> ReactionAnimation;

	bool bIsMoving = false;
	bool bIsEating = false;
	bool bIsReacting = false;
	// PlayReaction이 불릴 때마다 늘어난다. 프록시가 이 값이 바뀐 것을 보고 플레이어를 처음 위치로 되돌린다.
	int32 ReactionSerial = 0;
	float ReactionBlendSeconds = 0.2f;
	float ReactionPlayRate = 1.f;
	float MoveBlendInSeconds = 0.15f;
	float MoveBlendOutSeconds = 0.3f;
	float EatingBlendSeconds = 0.15f;
};
