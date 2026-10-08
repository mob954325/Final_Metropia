#include "MetropiaCorridorBase.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Metropia/Character/MetropiaCharacter.h"

AMetropiaCorridorBase::AMetropiaCorridorBase()
{
	PrimaryActorTick.bCanEverTick = false;

	rootScene = CreateDefaultSubobject<USceneComponent>(TEXT("rootScene"));
	RootComponent = rootScene;

	// corridorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CorridorMesh"));
	// corridorMesh->SetupAttachment(RootComponent);

	characterTriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("CharacterTriggerVolume"));
	characterTriggerVolume->SetupAttachment(RootComponent);
	characterTriggerVolume->SetBoxExtent(FVector(100.f, 100.f, 100.f));
	characterTriggerVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	characterTriggerVolume->SetGenerateOverlapEvents(true);
	characterTriggerVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	characterTriggerVolume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

bool AMetropiaCorridorBase::HasOverlappingCharacter() const
{
	return !overlappingCharacters.IsEmpty();
}

int32 AMetropiaCorridorBase::GetOverlappingCharacterCount() const
{
	return overlappingCharacters.Num();
}

void AMetropiaCorridorBase::BeginPlay()
{
	Super::BeginPlay();

	characterTriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnCharacterTriggerBeginOverlap);
	characterTriggerVolume->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnCharacterTriggerEndOverlap);
}

void AMetropiaCorridorBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AMetropiaCorridorBase::OnCharacterTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(OtherActor);
	if (!IsValid(Character))
	{
		return;
	}

	overlappingCharacters.AddUnique(Character);

	Character->ApplyCameraProfile(CorridorCameraProfile); // 복도용 카메라로 변경
}

void AMetropiaCorridorBase::OnCharacterTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(OtherActor);
	if (!Character)
	{
		return;
	}

	overlappingCharacters.Remove(Character);

	Character->RestoreDefaultCameraProfile(); // 카메라 프로파일 리셋
}
