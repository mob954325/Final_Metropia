/*
* [261001] 탈것 안에서 KawaiiPhysics가 탈것 이동량을 무시하게 하는 트리거 컴포넌트 추가
*/

/**
 * @class : 내부에 트리거 박스를 만들고, 안에 들어온 캐릭터의 KawaiiPhysics가 이동량을 무시하게 하는 컴포넌트
 * @date 2026-10-01
 */

#include "MetropiaKawaiiMoveIgnoreVolumeComponent.h"

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Metropia/Animation/MetropiaAnimInstance.h"

UMetropiaKawaiiMoveIgnoreVolumeComponent::UMetropiaKawaiiMoveIgnoreVolumeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetropiaKawaiiMoveIgnoreVolumeComponent::OnRegister()
{
	Super::OnRegister();

	CreateTriggerBox();
}

void UMetropiaKawaiiMoveIgnoreVolumeComponent::OnUnregister()
{
	LeaveAllCharacters();

	if (IsValid(TriggerBox))
	{
		TriggerBox->DestroyComponent();
		TriggerBox = nullptr;
	}

	Super::OnUnregister();
}

void UMetropiaKawaiiMoveIgnoreVolumeComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!IsValid(TriggerBox))
	{
		return;
	}

	// 시작할 때 이미 안에 서 있던 캐릭터도 같은 경로로 처리한다.
	TArray<UPrimitiveComponent*> OverlappingComponents;
	TriggerBox->GetOverlappingComponents(OverlappingComponents);
	for (UPrimitiveComponent* Component : OverlappingComponents)
	{
		if (IsValid(Component))
		{
			OnTriggerBeginOverlap(TriggerBox, Component->GetOwner(), Component, 0, false, FHitResult());
		}
	}
}

void UMetropiaKawaiiMoveIgnoreVolumeComponent::CreateTriggerBox()
{
	if (IsValid(TriggerBox))
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	TriggerBox = NewObject<UBoxComponent>(Owner,
		MakeUniqueObjectName(Owner, UBoxComponent::StaticClass(), TEXT("KawaiiMoveIgnoreTrigger")),
		RF_Transient | RF_TextExportTransient);
	TriggerBox->SetupAttachment(this);
	TriggerBox->SetBoxExtent(TriggerBoxExtent, false);
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);
	TriggerBox->SetCanEverAffectNavigation(false);
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnTriggerBeginOverlap);
	TriggerBox->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnTriggerEndOverlap);
	TriggerBox->RegisterComponent();
}

void UMetropiaKawaiiMoveIgnoreVolumeComponent::EnterCharacter(ACharacter* Character)
{
	if (InsideCharacters.Contains(Character))
	{
		return;
	}

	UMetropiaAnimInstance* AnimInstance = FindMetropiaAnimInstance(Character);
	if (!IsValid(AnimInstance))
	{
		return;
	}

	AnimInstance->AddKawaiiMoveIgnoreRequest();
	InsideCharacters.Add(Character);
}

void UMetropiaKawaiiMoveIgnoreVolumeComponent::LeaveCharacter(ACharacter* Character)
{
	if (InsideCharacters.Remove(Character) == 0)
	{
		return;
	}

	if (UMetropiaAnimInstance* AnimInstance = FindMetropiaAnimInstance(Character))
	{
		AnimInstance->RemoveKawaiiMoveIgnoreRequest();
	}
}

void UMetropiaKawaiiMoveIgnoreVolumeComponent::LeaveAllCharacters()
{
	// LeaveCharacter가 배열에서 지우므로 복사본을 돈다.
	const TArray<TWeakObjectPtr<ACharacter>> Characters = InsideCharacters;
	for (const TWeakObjectPtr<ACharacter>& Character : Characters)
	{
		if (Character.IsValid())
		{
			LeaveCharacter(Character.Get());
		}
	}

	InsideCharacters.Empty();
}

UMetropiaAnimInstance* UMetropiaKawaiiMoveIgnoreVolumeComponent::FindMetropiaAnimInstance(const ACharacter* Character)
{
	const USkeletalMeshComponent* Mesh = IsValid(Character) ? Character->GetMesh() : nullptr;
	return IsValid(Mesh) ? Cast<UMetropiaAnimInstance>(Mesh->GetAnimInstance()) : nullptr;
}

void UMetropiaKawaiiMoveIgnoreVolumeComponent::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	// 캐릭터의 다른 컴포넌트가 겹쳐도 같은 캐릭터로 여러 번 들어오지 않게 캡슐만 본다.
	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!IsValid(Character) || OtherComp != Character->GetCapsuleComponent())
	{
		return;
	}

	EnterCharacter(Character);
}

void UMetropiaKawaiiMoveIgnoreVolumeComponent::OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!IsValid(Character) || OtherComp != Character->GetCapsuleComponent())
	{
		return;
	}

	LeaveCharacter(Character);
}
