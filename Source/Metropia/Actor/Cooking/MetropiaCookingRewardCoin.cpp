#include "MetropiaCookingRewardCoin.h"
#include "Metropia/Components/Cooking/MetropiaCookingCoinAbsorberComponent.h"
#include "Metropia/Components/Cooking/MetropiaCookingCoinRewardComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMetropiaCookingRewardCoin::AMetropiaCookingRewardCoin()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	CoinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoinMesh"));
	SetRootComponent(CoinMesh);
	bReplicates = true;
	SetReplicateMovement(true);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	CoinMesh->SetStaticMesh(Mesh.Object);
	CoinMesh->SetMaterial(0, Material.Object);
	CoinMesh->SetRelativeScale3D(FVector(0.22f, 0.22f, 0.045f));
	CoinMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	// 코인끼리와 플레이어의 충돌은 무시하고 월드 지형의 물리 충돌만 처리한다.
	CoinMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	CoinMesh->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);
	CoinMesh->SetNotifyRigidBodyCollision(true);
	CoinMesh->SetUseCCD(true);
	CoinMesh->SetLinearDamping(0.15f);
	CoinMesh->SetAngularDamping(0.6f);
	CoinMesh->OnComponentHit.AddDynamic(this, &AMetropiaCookingRewardCoin::HandleHit);
	InitialLifeSpan = 20.f;
}

void AMetropiaCookingRewardCoin::BeginPlay()
{
	Super::BeginPlay();
	InitialScale = GetActorScale3D();
	SideSign = FMath::RandBool() ? 1.f : -1.f;
	if (!HasAuthority())
	{
		return;
	}
	CoinMesh->SetSimulatePhysics(true);
	const float Angle = FMath::FRandRange(0.f, 2.f * PI);
	const float Speed = FMath::Max(0.f, HorizontalSpeed) * FMath::FRandRange(0.6f, 1.f);
	CoinMesh->SetPhysicsLinearVelocity(FVector(FMath::Cos(Angle) * Speed, FMath::Sin(Angle) * Speed,
		FMath::Max(0.f, UpwardSpeed) * FMath::FRandRange(0.85f, 1.15f)));
	CoinMesh->SetPhysicsAngularVelocityInDegrees(FVector(LaunchAngularVelocity.X, LaunchAngularVelocity.Y * SideSign, LaunchAngularVelocity.Z));
}

void AMetropiaCookingRewardCoin::HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
	// 벽이나 천장 충돌은 바닥 충돌로 취급하지 않는다.
	if (bRequireGroundContact && State == EMetropiaCookingRewardCoinState::Falling && OtherActor != this && OtherComponent && Hit.ImpactNormal.Z >= FMath::Clamp(MinimumGroundNormalZ, 0.f, 1.f))
	{
		State = EMetropiaCookingRewardCoinState::Waiting;
		Elapsed = 0.f;
		OnGroundContact(Hit);
	}
}

void AMetropiaCookingRewardCoin::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || State == EMetropiaCookingRewardCoinState::Collected)
	{
		return;
	}
	if (!Absorber.IsValid() || !IsValid(Absorber->GetOwner()) || Absorber->GetOwner()->IsActorBeingDestroyed())
	{
		Destroy();
		return;
	}
	if (State == EMetropiaCookingRewardCoinState::Waiting ||
		(State == EMetropiaCookingRewardCoinState::Falling && !bRequireGroundContact))
	{
		Elapsed += DeltaSeconds;
		const float Delay = bRequireGroundContact ? GroundDelay : AirborneDuration;
		if (Elapsed < FMath::Max(0.f, Delay) || !Absorber.IsValid() || !IsValid(Absorber->GetOwner()) || Absorber->GetOwner()->IsActorBeingDestroyed())
		{
			return;
		}
		CoinMesh->SetSimulatePhysics(false);
		CoinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		StartLocation = GetActorLocation();
		const FVector Destination = Absorber->GetAttractionLocation();
		const FVector Side = FVector::CrossProduct((Destination - StartLocation).GetSafeNormal(), FVector::UpVector).GetSafeNormal();
		ControlLocation = (StartLocation + Destination) * 0.5f + FVector::UpVector * ArcHeight + Side * ArcSideways * SideSign;
		Elapsed = 0.f;
		State = EMetropiaCookingRewardCoinState::Attracting;
		OnAttractionStarted();
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
	if (State != EMetropiaCookingRewardCoinState::Attracting)
	{
		return;
	}
	if (!Absorber.IsValid() || !IsValid(Absorber->GetOwner()) || Absorber->GetOwner()->IsActorBeingDestroyed())
	{
		Destroy();
		return;
	}
	Elapsed += DeltaSeconds;
	const float Alpha = FMath::Clamp(Elapsed / FMath::Max(0.01f, AttractionDuration), 0.f, 1.f);
	const FRichCurve* ProgressCurve = AttractionProgressCurve.GetRichCurveConst();
	const float Progress = ProgressCurve && ProgressCurve->GetNumKeys() > 0
		? ProgressCurve->Eval(Alpha) : FMath::Pow(Alpha, FMath::Max(1.f, AttractionEaseExponent));
	// 곡선 값이 범위를 벗어나도 경로 안에서 이동하며 종료 시에는 목적지에 도착한다.
	const float T = Alpha >= 1.f ? 1.f : FMath::Clamp(Progress, 0.f, 1.f);
	// 끝점을 매 프레임 갱신해 움직이는 플레이어를 추적하는 이차 베지어 보간이다.
	const FVector Destination = Absorber->GetAttractionLocation();
	const FVector Position = FMath::Lerp(FMath::Lerp(StartLocation, ControlLocation, T),
		FMath::Lerp(ControlLocation, Destination, T), T);
	SetActorLocation(Position);
	AddActorLocalRotation(AttractionRotationRate * DeltaSeconds);
	SetActorScale3D(InitialScale * FMath::Lerp(1.f, FMath::Clamp(ArrivalScaleRatio, 0.f, 1.f), Alpha * Alpha * Alpha));
	if (Alpha >= 1.f)
	{
		// 상태를 먼저 잠가 이벤트 재진입으로 중복 지급되는 것을 방지한다.
		State = EMetropiaCookingRewardCoinState::Collected;
		bRewardResolved = true;
		Value = Absorber->ReceiveCoin(RewardComponent.Get(), RewardId);
		OnAbsorbed.Broadcast(Value);
		OnCollectionCompleted(Value);
		Destroy();
	}
}

void AMetropiaCookingRewardCoin::InitializeReward(UMetropiaCookingCoinRewardComponent* Component,
	const FGuid& InRewardId, UMetropiaCookingCoinAbsorberComponent* Target)
{
	RewardComponent = Component;
	RewardId = InRewardId;
	Absorber = Target;
}

void AMetropiaCookingRewardCoin::ReleaseUnabsorbedReward()
{
	if (!bRewardResolved && HasAuthority())
	{
		bRewardResolved = true;
		if (RewardComponent.IsValid())
		{
			RewardComponent->SettleCoinReward(RewardId, false);
		}
	}
}

void AMetropiaCookingRewardCoin::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 남은 코인의 첫 도착을 기다리되 모두 제거되면 확정 판매가를 예외 정산한다.
	ReleaseUnabsorbedReward();
	Super::EndPlay(EndPlayReason);
}
