#include "MetropiaAnimNotifyState_JustDodgeWindow.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Components/Character/MetropiaJustDodgeComponent.h"

namespace MetropiaJustDodgeWindowNotify
{
	/**
	 * 플레이어의 판정 창 컴포넌트를 찾는다.
	 * 싱글플레이 전제로 0번 플레이어를 본다. 전제가 깨지면 여기 한 곳만 고치면 된다.
	 */
	static UMetropiaJustDodgeComponent* FindPlayerJustDodge(const USkeletalMeshComponent* MeshComp)
	{
		if (!IsValid(MeshComp))
		{
			return nullptr;
		}

		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(MeshComp, 0);
		return IsValid(PlayerPawn) ? PlayerPawn->FindComponentByClass<UMetropiaJustDodgeComponent>() : nullptr;
	}
}

void UMetropiaAnimNotifyState_JustDodgeWindow::NotifyBegin(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	AActor* Attacker = IsValid(MeshComp) ? MeshComp->GetOwner() : nullptr;
	if (!IsValid(Attacker))
	{
		return;
	}

	if (UMetropiaJustDodgeComponent* JustDodge = MetropiaJustDodgeWindowNotify::FindPlayerJustDodge(MeshComp))
	{
		// 창의 길이는 이 구간의 길이 그대로다. 기획자가 몽타주에서 조절한 값이 곧 판정 너비다.
		JustDodge->OpenWindow(Attacker, TotalDuration, MaxDistanceToPlayer);
	}
}

void UMetropiaAnimNotifyState_JustDodgeWindow::NotifyEnd(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	AActor* Attacker = IsValid(MeshComp) ? MeshComp->GetOwner() : nullptr;
	if (!IsValid(Attacker))
	{
		return;
	}

	if (UMetropiaJustDodgeComponent* JustDodge = MetropiaJustDodgeWindowNotify::FindPlayerJustDodge(MeshComp))
	{
		JustDodge->CloseWindow(Attacker);
	}
}

FString UMetropiaAnimNotifyState_JustDodgeWindow::GetNotifyName_Implementation() const
{
	return TEXT("Just_Dodge_Window");
}
