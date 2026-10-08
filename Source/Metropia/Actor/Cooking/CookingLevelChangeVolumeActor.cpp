#include "CookingLevelChangeVolumeActor.h"

#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/GameInstance/SubSystem/MetropiaGameProgressSubsystem.h"

ACookingLevelChangeVolumeActor::ACookingLevelChangeVolumeActor()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->InitBoxExtent(FVector(100.0f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionObjectType(ECC_WorldDynamic);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);

	FirstVisitLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Levels/DungeonTest.DungeonTest")));
	SubsequentVisitLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Levels/DungeonTest_Stair.DungeonTest_Stair")));
}

void ACookingLevelChangeVolumeActor::BeginPlay()
{
	TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::HandleTriggerBeginOverlap);
	Super::BeginPlay();

	// 시작 시 이미 박스 안에 있는 플레이어도 진입으로 처리한다.
	TArray<AActor*> OverlappingPawns;
	TriggerBox->GetOverlappingActors(OverlappingPawns, APawn::StaticClass());
	for (AActor* Pawn : OverlappingPawns)
	{
		HandleTriggerBeginOverlap(TriggerBox, Pawn, nullptr, 0, false, FHitResult());
	}
}

TSoftObjectPtr<UWorld> ACookingLevelChangeVolumeActor::GetTargetLevel() const
{
	UGameInstance* GameInstance = GetGameInstance();
	const UMetropiaGameProgressSubsystem* Progress = IsValid(GameInstance)
		? GameInstance->GetSubsystem<UMetropiaGameProgressSubsystem>() : nullptr;
	if (!Progress || Progress->GetCookingLevelVisitCount() == 0)
	{
		return {};
	}

	return Progress->IsFirstCookingLevelVisit() ? FirstVisitLevel : SubsequentVisitLevel;
}

void ACookingLevelChangeVolumeActor::HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (bLevelChangeRequested || !IsValid(Pawn) || !Pawn->IsPlayerControlled())
	{
		return;
	}

	const TSoftObjectPtr<UWorld> TargetLevel = GetTargetLevel();
	if (TargetLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("Cooking level travel skipped: visit state or target level is not set. Actor=%s"), *GetName());
		return;
	}

	bLevelChangeRequested = true;
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, TargetLevel, true);
}
