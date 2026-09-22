#include "MetropiaLensFlareTriggerActor.h"

#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Vision/MetropiaLensFlareComponent.h"

AMetropiaLensFlareTriggerActor::AMetropiaLensFlareTriggerActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);

	TriggerBox->SetBoxExtent(FVector(400.f, 400.f, 200.f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionObjectType(ECC_WorldStatic);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);

	// 기획자가 배치하면서 바로 보여야 하므로 선택하지 않아도 그린다.
	TriggerBox->ShapeColor = FColor(255, 200, 80);
	TriggerBox->bDrawOnlyIfSelected = false;
}

void AMetropiaLensFlareTriggerActor::BeginPlay()
{
	Super::BeginPlay();

	// 화면 투영이 필요한 연출이라 뷰포트가 없는 곳에서는 아무 일도 하지 않는다.
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (TriggerMode == EMetropiaLensFlareTriggerMode::PlayerOverlap)
	{
		if (IsValid(TriggerBox))
		{
			TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleBeginOverlap);
		}
		return;
	}

	PrimaryActorTick.TickInterval = ScanInterval;
	SetActorTickEnabled(true);
}

void AMetropiaLensFlareTriggerActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ScanEnemiesInside();
}

void AMetropiaLensFlareTriggerActor::ResetTrigger()
{
	bAlreadyTriggered = false;
	if (TriggerMode == EMetropiaLensFlareTriggerMode::EnemiesInside)
	{
		SetActorTickEnabled(true);
	}
}

UMetropiaLensFlareComponent* AMetropiaLensFlareTriggerActor::GetLensFlare() const
{
	return UMetropiaLensFlareComponent::FindLocalPlayerLensFlare(this);
}

void AMetropiaLensFlareTriggerActor::ScanEnemiesInside()
{
	if (bTriggerOnce && bAlreadyTriggered)
	{
		SetActorTickEnabled(false);
		return;
	}

	UMetropiaLensFlareComponent* LensFlare = GetLensFlare();
	if (!IsValid(LensFlare) || !IsValid(TriggerBox))
	{
		// 플레이어가 아직 없을 수 있다. 다음 주기에 다시 본다.
		return;
	}

	TArray<AActor*> Overlapping;
	TriggerBox->GetOverlappingActors(Overlapping, AMetropiaEnemyCharacterBase::StaticClass());

	for (AActor* Enemy : Overlapping)
	{
		if (!IsValid(Enemy))
		{
			continue;
		}

		if (bShareSeenRecordWithComponent && LensFlare->HasSeenActor(Enemy))
		{
			continue;
		}

		FVector2D ScreenUV = FVector2D::ZeroVector;
		if (!LensFlare->IsActorOnScreen(Enemy, ScreenUV))
		{
			continue;
		}

		if (bShareSeenRecordWithComponent)
		{
			LensFlare->MarkActorSeen(Enemy);
		}

		LensFlare->TriggerFlareAt(ScreenUV, IntensityScale);
		bAlreadyTriggered = true;

		UE_LOG(LogMetropiaLensFlare, Log,
			TEXT("[LensFlare] 트리거 박스 %s: %s 가 화면에 잡힘 uv=(%.2f, %.2f) 세기배수=%.2f"),
			*GetName(), *GetNameSafe(Enemy), ScreenUV.X, ScreenUV.Y, IntensityScale);

		if (bTriggerOnce)
		{
			SetActorTickEnabled(false);
		}
		return;
	}
}

void AMetropiaLensFlareTriggerActor::HandleBeginOverlap(UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor, UPrimitiveComponent* /*OtherComp*/, int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/, const FHitResult& /*SweepResult*/)
{
	if (bTriggerOnce && bAlreadyTriggered)
	{
		return;
	}

	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PlayerController) || OtherActor != PlayerController->GetPawn())
	{
		// 적이나 투사체가 지나가도 터지면 안 된다. 로컬 플레이어만 본다.
		return;
	}

	UMetropiaLensFlareComponent* LensFlare = GetLensFlare();
	if (!IsValid(LensFlare))
	{
		return;
	}

	// 지정한 액터가 있으면 그쪽에서 빛이 오는 것처럼 보이게 한다. 없으면 박스 자리에서 나온다.
	const AActor* Origin = IsValid(FlareOriginActor) ? FlareOriginActor.Get() : this;
	LensFlare->TriggerFlareAtWorldLocation(Origin->GetActorLocation(), IntensityScale);
	bAlreadyTriggered = true;

	UE_LOG(LogMetropiaLensFlare, Log,
		TEXT("[LensFlare] 트리거 박스 %s: 플레이어 진입, 기준=%s 세기배수=%.2f"),
		*GetName(), *GetNameSafe(Origin), IntensityScale);
}
