#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "MetropiaAnimNotifyState_RollTrail.generated.h"

/**
 * @brief 구르는 동안 바디 트레일과 잔상을 켜 두는 노티파이 스테이트. ( 260917 : KAN-712 )
 * @details 시작 프레임에서 켜고 끝 프레임에서 끈다. 실제 재생은 UMetropiaRollFxComponent가 한다.
 *			끌 때 이미 나간 리본과 잔상은 지우지 않고 수명이 다할 때까지 둔다. 뚝 끊으면 어색하다.
 */
UCLASS(meta = (DisplayName = "Metropia Roll Trail"))
class METROPIA_API UMetropiaAnimNotifyState_RollTrail : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;
};
