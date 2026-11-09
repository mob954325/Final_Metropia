#include "MetropiaCorridorBase.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"

AMetropiaCorridorBase::AMetropiaCorridorBase()
{
	PrimaryActorTick.bCanEverTick = false;

	rootScene = CreateDefaultSubobject<USceneComponent>(TEXT("rootScene"));
	RootComponent = rootScene;

	FrontCharacterTriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("FrontCharacterTriggerVolume"));
	FrontCharacterTriggerVolume->SetupAttachment(RootComponent);
	BackCharacterTriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("BackCharacterTriggerVolume"));
	BackCharacterTriggerVolume->SetupAttachment(RootComponent);	
	CheckInsideTriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("CheckInsideTriggerVolume"));
	CheckInsideTriggerVolume->SetupAttachment(RootComponent);
	CheckInsideTriggerVolume->SetGenerateOverlapEvents(true);
	CheckInsideTriggerVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CheckInsideTriggerVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	CheckInsideTriggerVolume->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	WalkableCollider = CreateDefaultSubobject<UBoxComponent>(TEXT("WalkableCollider"));
	WalkableCollider->SetupAttachment(RootComponent);
	
}

bool AMetropiaCorridorBase::HasOverlappingCharacter() const
{
	return !OverlappingActors.IsEmpty();
}

int32 AMetropiaCorridorBase::GetOverlappingCharacterCount() const
{
	return OverlappingActors.Num();
}

void AMetropiaCorridorBase::BeginPlay()
{
	Super::BeginPlay();

	CheckInsideTriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnActorTriggerBeginOverlap);
	CheckInsideTriggerVolume->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnActorTriggerEndOverlap);

	FrontCharacterTriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnFrontCharacterTriggerBeginOverlap);
	FrontCharacterTriggerVolume->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnFrontCharacterTriggerEndOverlap);
	BackCharacterTriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnBackCharacterTriggerBeginOverlap);
	BackCharacterTriggerVolume->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnBackCharacterTriggerEndOverlap);

	BaseMeshToAttach = Cast<UPrimitiveComponent>(WalkableCollider);
}

void AMetropiaCorridorBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AMetropiaCorridorBase::OnFrontCharacterTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
}

void AMetropiaCorridorBase::OnFrontCharacterTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
}

void AMetropiaCorridorBase::OnBackCharacterTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
}

void AMetropiaCorridorBase::OnBackCharacterTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
}

void AMetropiaCorridorBase::OnActorTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	// 같은 액터의 다른 컴포넌트(메시, 콜리전 등)가 CheckInsideTriggerVolume과 겹쳐도 BeginOverlap이 호출된다.
	// 이때 OtherActor == this 이므로 자기 자신에게 Attach 하려는 시도를 막는다.
	if (!IsValid(OtherActor) || OtherActor == this)
	{
		return;
	}

	AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(OtherActor);
	if (Character)
	{
		UCharacterMovementComponent* movment = Character->GetCharacterMovement();
		if (!movment)
		{
			return;
		}
		
		if (BaseMeshToAttach)
		{
			Character->SetBase(BaseMeshToAttach);			
			movment->SetMovementMode(MOVE_Walking);
		}
	}
	else if (OtherActor->GetAttachParentActor() != this)
	{
		// 이미 이 복도에 붙어 있는 액터(원래 자식 액터, 같은 액터의 다른 컴포넌트가 먼저 겹친 경우)는 다시 붙이거나 기록하지 않는다.
		OtherActor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);

		// 파괴된 액터 기록은 이 시점에 정리한다.
		for (auto It = AttachedByCorridor.CreateIterator(); It; ++It)
		{
			if (!It->IsValid())
			{
				It.RemoveCurrent();
			}
		}
		AttachedByCorridor.Add(OtherActor);
	}

	OverlappingActors.AddUnique(OtherActor);
	
	// character일때는 movementBase를 사용해 붙인다
	// static일 때는 attach한다.
	
	// Character->ApplyCameraProfile(CorridorCameraProfile); // 복도용 카메라로 변경
}

void AMetropiaCorridorBase::OnActorTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!IsValid(OtherActor) || OtherActor == this)
	{
		return;
	}

	// 액터의 컴포넌트마다 End가 따로 온다. 다른 컴포넌트가 아직 점유 볼륨과 겹쳐 있으면 아직 나간 것이 아니다.
	// (엔진은 겹침 목록에서 먼저 지운 뒤 이 델리게이트를 부르므로 이 시점의 값이 정확하다.)
	if (CheckInsideTriggerVolume->IsOverlappingActor(OtherActor))
	{
		return;
	}

	OverlappingActors.Remove(OtherActor);

	AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(OtherActor);
	if (Character)
	{
		Character->RestoreDefaultCameraProfile(); // 카메라 프로파일 리셋
		return;
	}

	// 캐릭터가 아닌 액터는 Begin에서 이 복도가 붙인 것만 뗀다. 그 사이 다른 곳이 부모를 바꿨거나 파괴 중이면 건드리지 않는다.
	const bool bAttachedByCorridor = AttachedByCorridor.Remove(OtherActor) > 0;
	if (bAttachedByCorridor && !OtherActor->IsActorBeingDestroyed() && OtherActor->GetAttachParentActor() == this)
	{
		OtherActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	}
}
