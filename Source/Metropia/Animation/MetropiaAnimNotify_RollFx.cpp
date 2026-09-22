#include "MetropiaAnimNotify_RollFx.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Metropia/Components/Character/MetropiaRollFxComponent.h"

void UMetropiaAnimNotify_RollFx::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!IsValid(MeshComp))
	{
		return;
	}

	// 애니메이션 미리보기 창에는 월드가 없거나 오너가 없다. 그때는 그냥 넘어간다.
	AActor* Owner = MeshComp->GetOwner();
	UMetropiaRollFxComponent* RollFx = IsValid(Owner)
		? Owner->FindComponentByClass<UMetropiaRollFxComponent>()
		: nullptr;
	if (!IsValid(RollFx))
	{
		return;
	}

	switch (Event)
	{
	case EMetropiaRollFxEvent::GroundKick:
		RollFx->PlayGroundKick(FootSocketName);
		break;

	case EMetropiaRollFxEvent::Land:
		RollFx->PlayLandingDust();
		break;

	default:
		break;
	}
}

FString UMetropiaAnimNotify_RollFx::GetNotifyName_Implementation() const
{
	// 몽타주 타임라인에서 어느 쪽인지 바로 읽히게 한다.
	return Event == EMetropiaRollFxEvent::GroundKick ? TEXT("Roll_Kick") : TEXT("Roll_Land");
}
