/*
* [261102] 탄피 떨어지는 소리 노티파이 추가
* @date 2026-11-02
*/
#include "MetropiaAnimNotify_PlayCaseSound.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Metropia/AbilitySystem/Ability/MetropiaRangedAttack.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

void UMetropiaAnimNotify_PlayCaseSound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                               const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!IsValid(MeshComp))
	{
		return;
	}

	const UWorld* World = MeshComp->GetWorld();
	if (!IsValid(World) || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const UMetropiaRangedAttack* RangedAttack = UMetropiaRangedAttack::FindActiveOnActor(MeshComp->GetOwner());
	if (!RangedAttack || RangedAttack->CaseSoundId.IsNone())
	{
		return;
	}

	// 미리보기 월드처럼 사운드 서브시스템이 없으면 재생하지 않는다.
	if (!UMetropiaSoundFunctionLibrary::GetMetropiaSoundSubsystem(MeshComp))
	{
		return;
	}

	// 지연 중에 어빌리티가 끝나도 소리는 나야 하므로 ID를 지금 복사해 둔다.
	const FName CaseSoundId = RangedAttack->CaseSoundId;
	if (DelaySeconds <= 0.0f)
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(MeshComp, CaseSoundId, FVector::ZeroVector);
		return;
	}

	FTimerHandle TimerHandle;
	World->GetTimerManager().SetTimer(
		TimerHandle,
		FTimerDelegate::CreateWeakLambda(MeshComp, [MeshComp, CaseSoundId]()
		{
			UMetropiaSoundFunctionLibrary::PlaySFX(MeshComp, CaseSoundId, FVector::ZeroVector);
		}),
		DelaySeconds,
		false);
}
