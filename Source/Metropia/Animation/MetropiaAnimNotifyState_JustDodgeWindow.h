#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "MetropiaAnimNotifyState_JustDodgeWindow.generated.h"

/**
 * @brief 적 공격 몽타주에서 "지금 피하면 저스트"인 구간. ( 260919 : KAN-724 )
 * @details 시작 프레임에서 플레이어의 판정 창을 열고 끝 프레임에서 닫는다.
 *          판단은 UMetropiaJustDodgeComponent가 한다. 이 노티파이는 호출만 한다.
 *          UMetropiaAnimNotifyState_RollTrail과 같은 모양이다.
 *
 *          구간을 공격이 실제로 닿는 프레임 직전에 둔다. 길이가 곧 판정 창의 너비이므로
 *          짧을수록 어렵다. 0.2~0.4초에서 시작해 감을 보며 줄인다.
 */
UCLASS(meta = (DisplayName = "Metropia Just Dodge Window"))
class METROPIA_API UMetropiaAnimNotifyState_JustDodgeWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	// 이 거리 안의 플레이어에게만 창을 연다. 맵 반대편 적의 공격에 저스트가 나면 안 된다.
	UPROPERTY(EditAnywhere, Category="JustDodge", meta=(ClampMin="100.0"))
	float MaxDistanceToPlayer = 1200.f;
};
