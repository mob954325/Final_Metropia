/*
* [261102] 노티파이 시점부터 DelaySeconds 뒤에 재생하도록 지연 추가 (몽타주 길이를 넘는 지연 대응)
* @date 2026-11-02
*/
/*
* [261102] 탄피 떨어지는 소리 노티파이 추가
* @date 2026-11-02
*/
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaAnimNotify_PlayCaseSound.generated.h"

/**
 * @brief 사격 몽타주에서 탄피 떨어지는 소리(2D)를 재생하는 notify
 * @details 사격 몽타주는 여러 무기가 같이 쓴다. 소리는 지금 쏘고 있는 어빌리티의 CaseSoundId로 정하고,
 *			재생 시점은 몽타주에서 이 노티파이를 놓은 위치에 DelaySeconds를 더해 정한다. CaseSoundId가 비어 있으면 재생하지 않는다.
 *			몽타주 길이보다 긴 지연도 낼 수 있도록, 노티파이는 발사 시점에 놓고 지연은 타이머로 처리한다.
 */
UCLASS(meta = (DisplayName = "Metropia Play Case Sound"))
class METROPIA_API UMetropiaAnimNotify_PlayCaseSound : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

protected:
	// 노티파이 시점부터 탄피 소리가 나기까지의 지연(초). 0 이하면 바로 재생한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CaseSound", meta = (ClampMin = "0.0"))
	float DelaySeconds = 0.5f;
};
