/*
* [260714] 탄착 피격 이펙트 GameplayCueNotify_Static 신규 작성
* @date 2026-07-14
*/

#include "MetropiaHitEffectCueNotify.h"

#include "Engine/World.h"
#include "Metropia/Actor/Effect/MetropiaHitEffectActor.h"

UMetropiaHitEffectCueNotify::UMetropiaHitEffectCueNotify()
{
	HitEffectActorClass = AMetropiaHitEffectActor::StaticClass();
}

bool UMetropiaHitEffectCueNotify::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	// MyTarget은 큐를 실행한 ASC의 아바타(사수). 월드 컨텍스트 용도로만 쓴다.
	UWorld* World = IsValid(MyTarget) ? MyTarget->GetWorld() : nullptr;
	if (!World || !HitEffectActorClass)
	{
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMetropiaHitEffectActor* HitEffectActor = World->SpawnActor<AMetropiaHitEffectActor>(
		HitEffectActorClass,
		Parameters.Location,
		FRotator::ZeroRotator,
		SpawnParameters);
	if (!IsValid(HitEffectActor))
	{
		return false;
	}

	HitEffectActor->InitHitEffect(HitEffectWidgetClass);
	return true;
}
