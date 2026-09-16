
#include "MetropiaStationUIChangeActor.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Nodes/Attach/AttachToPlayerPawnCameraNode.h"

AMetropiaStationUIChangeActor::AMetropiaStationUIChangeActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(FName("TriggerBox"));
	TriggerBox->SetGenerateOverlapEvents(true);
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AMetropiaStationUIChangeActor::BeginPlay()
{
	Super::BeginPlay();	
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AMetropiaStationUIChangeActor::OnOverlapBegin);	
}


void AMetropiaStationUIChangeActor::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{	
	APawn* PlayerPawn = Cast<APawn>(OtherActor);
	if (!IsValid(PlayerPawn))
	{
		return;
	}
	
	UMetropiaWidgetFunctionLibrary::UBattleMainWidget_SetText_TextBlock_Map(PlayerPawn, TargetText); // 플레이어의 위젯 찾기		
}
