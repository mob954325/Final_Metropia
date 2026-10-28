#include "MetropiaTrainWindowEntryComponent.h"

#include "MetropiaEnemySpawnerActor.h"
#include "MetropiaTrainWindow.h"
#include "MetropiaTrainWindowBreakComponent.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"

namespace
{
	const FString WindowEntryLogicReason(TEXT("TrainWindowEntry"));

	FVector QuadraticBezier(const FVector& P0, const FVector& P1, const FVector& P2, double T)
	{
		const double U = 1.0 - T;
		return U * U * P0 + 2.0 * U * T * P1 + T * T * P2;
	}

	FVector QuadraticBezierTangent(const FVector& P0, const FVector& P1, const FVector& P2, double T)
	{
		return 2.0 * (1.0 - T) * (P1 - P0) + 2.0 * T * (P2 - P1);
	}
}

UMetropiaTrainWindowEntryComponent::UMetropiaTrainWindowEntryComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // 진입이 있는 동안에만 켠다
}

void UMetropiaTrainWindowEntryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AMetropiaEnemySpawnerActor* Spawner = BoundSpawner.Get())
	{
		Spawner->OnEnemySpawned.RemoveDynamic(this, &UMetropiaTrainWindowEntryComponent::HandleEnemySpawned);
	}
	CancelAll();
	Super::EndPlay(EndPlayReason);
}

void UMetropiaTrainWindowEntryComponent::BindSpawner(AMetropiaEnemySpawnerActor* Spawner)
{
	if (!IsValid(Spawner))
	{
		return;
	}
	BoundSpawner = Spawner;
	Spawner->OnEnemySpawned.AddUniqueDynamic(this, &UMetropiaTrainWindowEntryComponent::HandleEnemySpawned);
}

void UMetropiaTrainWindowEntryComponent::Arm()
{
	bArmed = bUseWindowEntry;
}

void UMetropiaTrainWindowEntryComponent::HandleEnemySpawned(AMetropiaEnemyCharacterBase* Enemy)
{
	if (!bArmed || !bUseWindowEntry || !IsValid(Enemy))
	{
		return;
	}
	BeginEntry(Enemy, Enemy->GetActorLocation());
}

UMetropiaTrainWindowBreakComponent* UMetropiaTrainWindowEntryComponent::GetBreakComponent() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UMetropiaTrainWindowBreakComponent>() : nullptr;
}

AMetropiaTrainWindow* UMetropiaTrainWindowEntryComponent::AssignWindow(const FVector& SpawnLocation)
{
	const UMetropiaTrainWindowBreakComponent* BreakComp = GetBreakComponent();
	if (!BreakComp)
	{
		return nullptr;
	}

	// 배정된 몬스터가 가장 적은 창문 중에서 스폰 위치와 가장 가까운 창문
	AMetropiaTrainWindow* Best = nullptr;
	int32 BestCount = MAX_int32;
	double BestDistSq = MAX_dbl;
	for (const TWeakObjectPtr<AMetropiaTrainWindow>& Candidate : BreakComp->GetWindows())
	{
		AMetropiaTrainWindow* Window = Candidate.Get();
		if (!Window)
		{
			continue;
		}
		const int32 Count = AssignedCounts.FindRef(Window);
		const double DistSq = FVector::DistSquared(Window->GetEntryStartWorld(), SpawnLocation);
		if (Count < BestCount || (Count == BestCount && DistSq < BestDistSq))
		{
			Best = Window;
			BestCount = Count;
			BestDistSq = DistSq;
		}
	}

	if (Best)
	{
		++AssignedCounts.FindOrAdd(Best);
	}
	return Best;
}

FVector UMetropiaTrainWindowEntryComponent::FindLandingCenter(const AMetropiaTrainWindow* Window, const AMetropiaEnemyCharacterBase* Enemy, const FVector& HorizontalOffset) const
{
	const FVector Reference = Window->GetEntryLandingWorld() + HorizontalOffset;
	const float HalfHeight = Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	FCollisionQueryParams Query(SCENE_QUERY_STAT(MetropiaTrainWindowEntryFloor), false, Enemy);
	Query.AddIgnoredActor(Window); // 열차 바닥은 소유 액터의 메시이므로 무시하지 않는다. 창문 액터만 제외한다.

	// 착지 기준점은 열차 안쪽이므로 그 높이에서 아래로 쏜다. 위에서 쏘면 천장 윗면에 맞는다.
	FHitResult Floor;
	const FVector TraceStart = Reference + FVector(0.0, 0.0, 10.0);
	const FVector TraceEnd = Reference - FVector(0.0, 0.0, FloorTraceDistance);
	if (GetWorld()->LineTraceSingleByObjectType(Floor, TraceStart, TraceEnd, FCollisionObjectQueryParams(ECC_WorldStatic), Query))
	{
		return FVector(Reference.X, Reference.Y, Floor.ImpactPoint.Z + HalfHeight + 2.0);
	}

	UE_LOG(LogTemp, Warning, TEXT("MetropiaTrainWindowEntry: no floor found below the landing point of %s. Using the point height."), *GetNameSafe(Window));
	return Reference;
}

void UMetropiaTrainWindowEntryComponent::HoldEnemy(FEntry& Entry)
{
	AMetropiaEnemyCharacterBase* Enemy = Entry.Enemy.Get();
	if (!Enemy)
	{
		return;
	}

	Entry.bWasInvulnerable = IMetropiaCombatInterface::Execute_IsInvulnerable(Enemy);
	Enemy->SetInvulnerable(true);

	// 스포너가 이미 AI를 켰으므로 이동을 멈추고 비헤이비어 트리를 일시정지한다. (에어 넉백과 같은 방식)
	if (AAIController* AI = Cast<AAIController>(Enemy->GetController()))
	{
		AI->StopMovement();
		if (UBrainComponent* Brain = AI->GetBrainComponent())
		{
			Brain->PauseLogic(WindowEntryLogicReason);
		}
	}
}

void UMetropiaTrainWindowEntryComponent::ReleaseEnemy(FEntry& Entry)
{
	AMetropiaEnemyCharacterBase* Enemy = Entry.Enemy.Get();
	if (!Enemy)
	{
		return;
	}

	Enemy->SetActorHiddenInGame(false);
	Enemy->GetCapsuleComponent()->SetCollisionEnabled(Entry.OriginalCollision);
	Enemy->GetCharacterMovement()->SetDefaultMovementMode();
	Enemy->SetInvulnerable(Entry.bWasInvulnerable);

	if (AAIController* AI = Cast<AAIController>(Enemy->GetController()))
	{
		if (UBrainComponent* Brain = AI->GetBrainComponent())
		{
			Brain->ResumeLogic(WindowEntryLogicReason);
		}
	}
}

void UMetropiaTrainWindowEntryComponent::AbortEntry(FEntry& Entry)
{
	AMetropiaEnemyCharacterBase* Enemy = Entry.Enemy.Get();
	if (!Enemy)
	{
		return;
	}

	Enemy->GetCapsuleComponent()->SetCollisionEnabled(Entry.OriginalCollision);
	Enemy->SetInvulnerable(Entry.bWasInvulnerable);
}

bool UMetropiaTrainWindowEntryComponent::BeginEntry(AMetropiaEnemyCharacterBase* Enemy, const FVector& SpawnLocation)
{
	if (!IsValid(Enemy))
	{
		return false;
	}

	AMetropiaTrainWindow* Window = AssignWindow(SpawnLocation);
	if (!Window)
	{
		UE_LOG(LogTemp, Warning, TEXT("MetropiaTrainWindowEntry: no window available for %s."), *GetNameSafe(Enemy));
		return false;
	}

	FEntry& Entry = Entries.AddDefaulted_GetRef();
	Entry.Enemy = Enemy;
	Entry.Window = Window;

	UCapsuleComponent* Capsule = Enemy->GetCapsuleComponent();
	Entry.HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	Entry.Radius = Capsule->GetScaledCapsuleRadius();
	Entry.OriginalCollision = Capsule->GetCollisionEnabled();

	// 곡선: 시작점 - 창문 중심 - 착지점. 이차 베지에의 t=0.5가 창문 중심을 지나도록 제어점을 잡는다.
	Entry.Start = Window->GetEntryStartWorld();

	// AssignWindow가 이미 개수를 올렸으므로 이 몬스터의 순번은 개수 - 1이다. 순번마다 좌우로 번갈아 벌린다.
	const int32 Order = AssignedCounts.FindRef(Window) - 1;
	const double Side = (Order % 2 == 0) ? -1.0 : 1.0;
	const FVector SpreadOffset = Window->GetActorRightVector() * Side * LandingSpread * (1 + Order / 2);
	Entry.End = FindLandingCenter(Window, Enemy, SpreadOffset);

	const FVector WindowCenter = Window->GetActorLocation();
	Entry.Control = 2.0 * WindowCenter - 0.5 * (Entry.Start + Entry.End);

	const FVector Inward = -Window->GetActorForwardVector();
	Entry.UprightRotation = FRotator(0.0, Inward.Rotation().Yaw, 0.0);

	Entry.StartDelay = BaseDelay + FMath::FRand() * RandomDelay;
	Entry.PhaseStartTime = GetWorld()->GetTimeSeconds();
	Entry.Phase = EPhase::Waiting;

	// 이동을 멈추고 바깥 시작점에서 숨겨 둔다. 이 시점부터 AI는 멈춘다.
	Enemy->GetCharacterMovement()->StopMovementImmediately();
	Enemy->GetCharacterMovement()->DisableMovement();
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Enemy->SetActorHiddenInGame(true);
	Enemy->SetActorLocationAndRotation(Entry.Start, Entry.UprightRotation, false, nullptr, ETeleportType::TeleportPhysics);
	HoldEnemy(Entry);

	SetComponentTickEnabled(true);
	return true;
}

void UMetropiaTrainWindowEntryComponent::CancelAll()
{
	for (FEntry& Entry : Entries)
	{
		ReleaseEnemy(Entry);
	}
	Entries.Reset();
	AssignedCounts.Reset();
	SetComponentTickEnabled(false);
}

void UMetropiaTrainWindowEntryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const double Now = GetWorld()->GetTimeSeconds();
	UMetropiaTrainWindowBreakComponent* BreakComp = GetBreakComponent();

	for (int32 i = Entries.Num() - 1; i >= 0; --i)
	{
		FEntry& Entry = Entries[i];
		AMetropiaEnemyCharacterBase* Enemy = Entry.Enemy.Get();
		AMetropiaTrainWindow* Window = Entry.Window.Get();
		if (!Enemy || !Window)
		{
			Entries.RemoveAtSwap(i); // 몬스터가 사라졌다. 복원할 대상이 없다.
			continue;
		}

		// 스포너 KillAll 등으로 풀에 돌아갔거나 죽었다면 연출을 중단한다. (풀의 몬스터를 보이게 하면 안 된다)
		if (Enemy->IsPooledIdle() || IMetropiaCombatInterface::Execute_IsDead(Enemy))
		{
			AbortEntry(Entry);
			Entries.RemoveAtSwap(i);
			continue;
		}

		const double Elapsed = Now - Entry.PhaseStartTime;

		if (Entry.Phase == EPhase::Waiting)
		{
			if (Elapsed >= Entry.StartDelay)
			{
				Enemy->SetActorHiddenInGame(false);
				Entry.Phase = EPhase::Flying;
				Entry.PhaseStartTime = Now;
			}
			continue;
		}

		if (Entry.Phase == EPhase::Flying)
		{
			const double T = FMath::Clamp(Elapsed / EntryDuration, 0.0, 1.0);
			const double Alpha = FMath::InterpEaseIn(0.0, 1.0, T, 1.4);

			const FVector Position = QuadraticBezier(Entry.Start, Entry.Control, Entry.End, Alpha);
			const FVector Tangent = QuadraticBezierTangent(Entry.Start, Entry.Control, Entry.End, Alpha).GetSafeNormal();

			// 몸을 눕혔다가 착지 직전에 일으켜 세운다
			const double PitchBlend = FMath::SmoothStep(0.0, 0.25, T) * (1.0 - FMath::SmoothStep(0.75, 1.0, T));
			const double Pitch = DivePitch * PitchBlend;
			const FRotator Rotation(Pitch, Entry.UprightRotation.Yaw, 0.0);

			const FVector PreviousPosition = Enemy->GetActorLocation();
			Enemy->SetActorLocationAndRotation(Position, Rotation, false, nullptr, ETeleportType::TeleportPhysics);

			// 몸의 앞쪽 끝이 창문 면을 지나는 순간 유리를 깬다. 눕힌 몬스터는 캡슐 중심보다 한참 앞이 먼저 닿는다.
			if (!Entry.bGlassBroken && BreakComp)
			{
				const double FrontExtent = Entry.HalfHeight * FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Pitch))) + Entry.Radius * FMath::Abs(FMath::Cos(FMath::DegreesToRadians(Pitch)));
				const FTransform WindowXf = Window->GetActorTransform();
				const FVector FrontNow = Position + Tangent * FrontExtent;
				const double FrontLocalX = WindowXf.InverseTransformPosition(FrontNow).X;
				if (FrontLocalX <= 0.0)
				{
					const FVector FrontPrev = PreviousPosition + Tangent * FrontExtent;
					const double PrevLocalX = WindowXf.InverseTransformPosition(FrontPrev).X;
					const double CrossAlpha = (PrevLocalX > 0.0 && PrevLocalX != FrontLocalX) ? PrevLocalX / (PrevLocalX - FrontLocalX) : 1.0;
					const FVector ImpactPoint = FMath::Lerp(FrontPrev, FrontNow, CrossAlpha);

					BreakComp->BreakWindowAt(Window, ImpactPoint, Tangent, ImpactStrength);
					Entry.bGlassBroken = true;
				}
			}

			if (T >= 1.0)
			{
				// 곡선이 유리를 놓쳤더라도 착지할 때는 깨진 상태여야 한다
				if (!Entry.bGlassBroken && BreakComp)
				{
					BreakComp->BreakWindowAt(Window, Window->GetActorLocation(), -Window->GetActorForwardVector(), ImpactStrength);
					Entry.bGlassBroken = true;
				}
				Enemy->SetActorLocationAndRotation(Entry.End, Entry.UprightRotation, false, nullptr, ETeleportType::TeleportPhysics);
				Entry.Phase = EPhase::Landing;
				Entry.PhaseStartTime = Now;
			}
			continue;
		}

		// Landing
		if (Elapsed >= LandingPause)
		{
			ReleaseEnemy(Entry);
			Entries.RemoveAtSwap(i);
		}
	}

	if (Entries.IsEmpty())
	{
		SetComponentTickEnabled(false);
	}
}
