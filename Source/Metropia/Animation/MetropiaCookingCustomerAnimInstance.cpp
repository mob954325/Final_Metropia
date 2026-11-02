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
		// 반응은 식사 위에 얹는 1회 재생 레이어다. 끝나면 마지막 자세를 유지하고 StopReaction에서 걷어 낸다.
		ReactionBlend.A.SetLinkNode(&EatingBlend);
		ReactionBlend.B.SetLinkNode(&ReactionPlayer);
		ReactionPlayer.SetLoopAnimation(false);
	}

	virtual FAnimNode_Base* GetCustomRootNode() override { return &ReactionBlend; }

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

		ReactionPlayer.SetSequence(Instance->ReactionAnimation);
		ReactionPlayer.SetPlayRate(Instance->ReactionPlayRate);
		if (LastReactionSerial != Instance->ReactionSerial)
		{
			// 반응이 이미 재생 중이어도 새 요청은 처음부터 다시 보여 준다.
			LastReactionSerial = Instance->ReactionSerial;
			ReactionPlayer.SetAccumulatedTime(0.f);
		}
		ReactionBlend.bAlphaBoolEnabled = Instance->bIsReacting;
		ReactionBlend.AlphaBoolBlend.BlendInTime = Instance->ReactionBlendSeconds;
		ReactionBlend.AlphaBoolBlend.BlendOutTime = Instance->ReactionBlendSeconds;
	}

	virtual void PostUpdate(UAnimInstance* InAnimInstance) const override
	{
		FAnimInstanceProxy::PostUpdate(InAnimInstance);
		auto* Instance = CastChecked<UMetropiaCookingCustomerAnimInstance>(InAnimInstance);
		Instance->MoveBlendAlpha = MovementBlend.GetBlendAlpha();
		Instance->EatingBlendAlpha = EatingBlend.GetBlendAlpha();
		Instance->ReactionBlendAlpha = ReactionBlend.GetBlendAlpha();
	}

private:
	FAnimNode_SequencePlayer_Standalone IdlePlayer;
	FAnimNode_SequencePlayer_Standalone MovePlayer;
	FAnimNode_SequencePlayer_Standalone EatingPlayer;
	FAnimNode_SequencePlayer_Standalone ReactionPlayer;
	MetropiaCookingCustomerAnimation::FCustomerBlendNode MovementBlend;
	MetropiaCookingCustomerAnimation::FCustomerBlendNode EatingBlend;
	MetropiaCookingCustomerAnimation::FCustomerBlendNode ReactionBlend;
	int32 LastReactionSerial = 0;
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

bool UMetropiaCookingCustomerAnimInstance::PlayReaction(UAnimSequenceBase* Reaction, float BlendSeconds, float PlayRate)
{
	if (!IsValid(Reaction))
	{
		return false;
	}

	ReactionAnimation = Reaction;
	ReactionBlendSeconds = FMath::Max(0.f, BlendSeconds);
	// 0 이하는 정지하거나 거꾸로 재생되므로 받아들이지 않는다.
	ReactionPlayRate = FMath::Max(PlayRate, 0.1f);
	bIsReacting = true;
	++ReactionSerial;
	return true;
}

void UMetropiaCookingCustomerAnimInstance::StopReaction()
{
	// 블렌드 아웃 동안 시퀀스가 필요하므로 ReactionAnimation은 남겨 둔다.
	bIsReacting = false;
}

FAnimInstanceProxy* UMetropiaCookingCustomerAnimInstance::CreateAnimInstanceProxy()
{
	return new FMetropiaCookingCustomerAnimInstanceProxy(this);
}

void UMetropiaCookingCustomerAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FMetropiaCookingCustomerAnimInstanceProxy*>(InProxy);
}
