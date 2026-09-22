#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaAnimNotify_RollFx.generated.h"

UENUM(BlueprintType)
enum class EMetropiaRollFxEvent : uint8
{
	// 발이 땅을 강하게 차는 프레임. 발 소켓 아래 지면에 먼지와 파편을 뿌린다.
	GroundKick	UMETA(DisplayName = "땅 차기"),

	// 구르기를 마치고 착지하는 프레임. 기존 발자국 더스트를 그대로 쓴다.
	Land		UMETA(DisplayName = "착지 더스트"),
};

/**
 * @brief 구르기 연출을 한 프레임에 터뜨리는 노티파이. ( 260917 : KAN-712 )
 * @details 실제 재생은 캐릭터의 UMetropiaRollFxComponent가 한다. 이 노티파이는 시점만 정한다.
 *			컴포넌트가 없으면 조용히 아무 일도 하지 않으므로, 이 노티파이가 붙은 몽타주를
 *			다른 캐릭터가 재생해도 안전하다.
 */
UCLASS(meta = (DisplayName = "Metropia Roll FX"))
class METROPIA_API UMetropiaAnimNotify_RollFx : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RollFx")
	EMetropiaRollFxEvent Event = EMetropiaRollFxEvent::GroundKick;

	// 땅 차기에서 기준이 될 발 소켓/본. 비워두면 메시 원점에서 아래로 쏜다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RollFx", meta = (EditCondition = "Event == EMetropiaRollFxEvent::GroundKick"))
	FName FootSocketName = TEXT("foot_r");
};
