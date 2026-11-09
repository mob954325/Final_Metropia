/*
* [261105] 명중 연출을 컨트롤러 소유 크로스헤어 커서 인스턴스에 연결
* @date 2026-11-05
* [260714] 탄착 피격 이펙트 GameplayCueNotify_Static 신규 작성
* [260720] 하나의 큐가 월드재생이펙트(탄착 위치)와 크로스헤어이펙트(화면중앙)를 함께 표시하도록 확장
* [260914] 탄착 대상이 Pawn인지 (타겟인지) 검사하는 로직 OnExcute처음에 추가
*/

#include "MetropiaHitEffectCueNotify.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Metropia/Actor/Effect/MetropiaHitEffectActor.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"
#include "Metropia/Niagara/MetropiaBloodDecalSubsystem.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/UI/Battle/Crosshair/MetropiaCrosshairWidget.h"

UMetropiaHitEffectCueNotify::UMetropiaHitEffectCueNotify()
{
	HitEffectActorClass = AMetropiaHitEffectActor::StaticClass();
}

bool UMetropiaHitEffectCueNotify::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	// 타겟 유효하지않으면 아니면 스킵
	if (!Parameters.TargetAttachComponent.IsValid())
	{
		return false;
	}
	
	// 타겟이 Pawn이 아니면 스킵
	USceneComponent* TargetComp = Parameters.TargetAttachComponent.Get();
	APawn* TargetPawn = TargetComp ? Cast<APawn>(TargetComp->GetOwner()) : nullptr;
	if (!TargetPawn)
	{
		return false;
	}
	
	
	// MyTarget은 큐를 실행한 ASC의 아바타(사수). 월드 컨텍스트와 크로스헤어 로컬 게이트에 쓴다.
	UWorld* World = IsValid(MyTarget) ? MyTarget->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	bool bShown = false;

	// [월드재생이펙트] 탄착 위치에 액터 스폰 (모든 클라이언트에서 로컬 실행)
	if (HitEffectActorClass && WorldHitEffectWidgetClass)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AMetropiaHitEffectActor* HitEffectActor = World->SpawnActor<AMetropiaHitEffectActor>(
			HitEffectActorClass,
			Parameters.Location,
			FRotator::ZeroRotator,
			SpawnParameters);
		if (IsValid(HitEffectActor))
		{
			HitEffectActor->InitHitEffect(WorldHitEffectWidgetClass, WorldHitAnimationName);
			bShown = true;
		}
	}

	// [크로스헤어이펙트] 사수 본인 화면의 WBP_Crosshair 메인 캔버스 중앙에 위젯 표시
	// 큐는 각 클라이언트 로컬에서 실행되므로, MyTarget(사수 폰)이 로컬 조종 폰일 때만 표시한다.
	if (CrosshairHitEffectWidgetClass)
	{
		if (const APawn* InstigatorPawn = Cast<APawn>(MyTarget); InstigatorPawn && InstigatorPawn->IsLocallyControlled())
		{
			if (const AMetropiaPlayerController* PlayerController = Cast<AMetropiaPlayerController>(InstigatorPawn->GetController()))
			{
				if (UMetropiaCrosshairWidget* CrosshairWidget = PlayerController->GetBattleCrosshairCursor())
				{
					// 위젯 생성·중앙 정렬·애니 이름 주입은 크로스헤어 위젯이 자신의 메인 캔버스에 대해 처리한다.
					CrosshairWidget->PlayHitEffect(CrosshairHitEffectWidgetClass, CrosshairHitAnimationName);
					bShown = true;
				}
			}
		}
	}

	// [혈흔이펙트] 피격 대상이 CanBleed()인 적이면 파티클 + 바닥 데칼을 재생한다.
	if (BloodNiagaraTag.IsValid())
	{
		AActor* HitTargetActor = Parameters.TargetAttachComponent.IsValid()
			? Parameters.TargetAttachComponent->GetOwner()
			: nullptr;

		if (IsValid(HitTargetActor)
			&& HitTargetActor->Implements<UMetropiaCombatInterface>()
			&& IMetropiaCombatInterface::Execute_CanBleed(HitTargetActor))
		{
			UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(World, BloodNiagaraTag, Parameters.Location);

			if (UGameInstance* GameInstance = World->GetGameInstance())
			{
				if (UMetropiaBloodDecalSubsystem* BloodDecalSubsystem = GameInstance->GetSubsystem<UMetropiaBloodDecalSubsystem>())
				{
					BloodDecalSubsystem->RequestGroundDecal(World, Parameters.Location);
				}
			}
		}
	}

	return bShown;
}
