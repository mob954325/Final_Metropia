#include "MetropiaCookingCustomerAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNode_SequencePlayer.h"
#include "AnimNodes/AnimNode_TwoWayBlend.h"

namespace MetropiaCookingCustomerAnimation
{
	struct FCustomerBlendNode : FAnimNode_TwoWayBlend
	{
		FCustomerBlendNode()
		{
			AlphaInputType = EAnimAlphaInputType::Bool;
			bAlphaBoolEnabled = false;
			AlphaBoolBlend.BlendOption = EAlphaBlendOption::Cubic;
		}

		float GetBlendAlpha() const { return InternalBlendAlpha; }
	};
}

struct FMetropiaCookingCustomerAnimInstanceProxy : FAnimInstanceProxy
{
	explicit FMetropiaCookingCustomerAnimInstanceProxy(UAnimInstance* Instance)
		: FAnimInstanceProxy(Instance)
	{
		MovementBlend.A.SetLinkNode(&IdlePlayer);
		MovementBlend.B.SetLinkNode(&MovePlayer);
		EatingBlend.A.SetLinkNode(&MovementBlend);
		EatingBlend.B.SetLinkNode(&EatingPlayer);
	}

	virtual FAnimNode_Base* GetCustomRootNode() override { return &EatingBlend; }

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
		const auto* Instance = CastChecked<UMetropiaCookingCustomerAnimInstance>(InAnimInstance);

		// 게임 스레드에서 설정을 복사해 애니메이션 작업 스레드가 캐릭터를 직접 읽지 않게 한다.
		IdlePlayer.SetSequence(Instance->IdleAnimation);
		MovePlayer.SetSequence(Instance->MoveAnimation);
		EatingPlayer.SetSequence(Instance->EatingAnimation);
		MovementBlend.bAlphaBoolEnabled = Instance->bIsMoving;
		MovementBlend.AlphaBoolBlend.BlendInTime = Instance->MoveBlendInSeconds;
		MovementBlend.AlphaBoolBlend.BlendOutTime = Instance->MoveBlendOutSeconds;
		EatingBlend.bAlphaBoolEnabled = Instance->bIsEating;
		EatingBlend.AlphaBoolBlend.BlendInTime = Instance->EatingBlendSeconds;
		EatingBlend.AlphaBoolBlend.BlendOutTime = Instance->EatingBlendSeconds;
	}

	virtual void PostUpdate(UAnimInstance* InAnimInstance) const override
	{
		FAnimInstanceProxy::PostUpdate(InAnimInstance);
		auto* Instance = CastChecked<UMetropiaCookingCustomerAnimInstance>(InAnimInstance);
		Instance->MoveBlendAlpha = MovementBlend.GetBlendAlpha();
		Instance->EatingBlendAlpha = EatingBlend.GetBlendAlpha();
	}

private:
	FAnimNode_SequencePlayer_Standalone IdlePlayer;
	FAnimNode_SequencePlayer_Standalone MovePlayer;
	FAnimNode_SequencePlayer_Standalone EatingPlayer;
	MetropiaCookingCustomerAnimation::FCustomerBlendNode MovementBlend;
	MetropiaCookingCustomerAnimation::FCustomerBlendNode EatingBlend;
};

void UMetropiaCookingCustomerAnimInstance::SetAnimationState(
	UAnimSequenceBase* Idle, UAnimSequenceBase* Move, UAnimSequenceBase* Eating,
	bool bMoving, bool bEating, float MoveBlendIn, float MoveBlendOut, float EatingBlend)
{
	// 누락된 애님은 사용 가능한 기본 자세로 대체해 블렌드 중 기준 포즈로 튀지 않게 한다.
	UAnimSequenceBase* Fallback = IsValid(Idle) ? Idle : (IsValid(Move) ? Move : Eating);
	IdleAnimation = IsValid(Idle) ? Idle : Fallback;
	MoveAnimation = IsValid(Move) ? Move : Fallback;
	EatingAnimation = IsValid(Eating) ? Eating : Fallback;
	bIsMoving = bMoving;
	bIsEating = bEating && IsValid(Eating);
	MoveBlendInSeconds = FMath::Max(0.f, MoveBlendIn);
	MoveBlendOutSeconds = FMath::Max(0.f, MoveBlendOut);
	EatingBlendSeconds = FMath::Max(0.f, EatingBlend);
}

FAnimInstanceProxy* UMetropiaCookingCustomerAnimInstance::CreateAnimInstanceProxy()
{
	return new FMetropiaCookingCustomerAnimInstanceProxy(this);
}

void UMetropiaCookingCustomerAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FMetropiaCookingCustomerAnimInstanceProxy*>(InProxy);
}
