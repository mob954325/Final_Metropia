#include "MetropiaAnimNotifyState_RollTrail.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Metropia/Components/Character/MetropiaRollFxComponent.h"

namespace MetropiaRollTrailNotify
{
	static UMetropiaRollFxComponent* FindRollFx(const USkeletalMeshComponent* MeshComp)
	{
		if (!IsValid(MeshComp))
		{
			return nullptr;
		}

		AActor* Owner = MeshComp->GetOwner();
		return IsValid(Owner) ? Owner->FindComponentByClass<UMetropiaRollFxComponent>() : nullptr;
	}
}

void UMetropiaAnimNotifyState_RollTrail::NotifyBegin(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (UMetropiaRollFxComponent* RollFx = MetropiaRollTrailNotify::FindRollFx(MeshComp))
	{
		RollFx->StartRollTrail();
	}
}

void UMetropiaAnimNotifyState_RollTrail::NotifyEnd(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (UMetropiaRollFxComponent* RollFx = MetropiaRollTrailNotify::FindRollFx(MeshComp))
	{
		RollFx->StopRollTrail();
	}
}

FString UMetropiaAnimNotifyState_RollTrail::GetNotifyName_Implementation() const
{
	return TEXT("Roll_Trail");
}
