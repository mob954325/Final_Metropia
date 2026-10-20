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
	else
	{
		OtherActor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
	}

	OverlappingActors.AddUnique(OtherActor);
	
	// character일때는 movementBase를 사용해 붙인다
	// static일 때는 attach한다.
	
	// Character->ApplyCameraProfile(CorridorCameraProfile); // 복도용 카메라로 변경
}

void AMetropiaCorridorBase::OnActorTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(OtherActor);
	if (!Character)
	{
		return;
	}

	OverlappingActors.Remove(Character);

	Character->RestoreDefaultCameraProfile(); // 카메라 프로파일 리셋
}
