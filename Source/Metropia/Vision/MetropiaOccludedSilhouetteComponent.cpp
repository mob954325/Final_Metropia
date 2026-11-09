/*
* [261106] 벽에 가려진 정도를 MPC_OccludedSilhouette에 매 틱 반영하는 컴포넌트 추가
* @date 2026-11-06
*/

#include "MetropiaOccludedSilhouetteComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "UObject/ConstructorHelpers.h"

UMetropiaOccludedSilhouetteComponent::UMetropiaOccludedSilhouetteComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	// 카메라 위치가 이번 프레임 값으로 정해진 뒤에 잰다.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;

	static ConstructorHelpers::FObjectFinder<UMaterialParameterCollection> CollectionFinder(TEXT("/Game/Visual/MPC_OccludedSilhouette.MPC_OccludedSilhouette"));
	if (CollectionFinder.Succeeded())
	{
		Collection = CollectionFinder.Object;
	}
}

void UMetropiaOccludedSilhouetteComponent::BeginPlay()
{
	Super::BeginPlay();

	// 로컬 플레이어가 아니면 MPC를 건드리지 않는다. (MPC는 화면 전체에 하나)
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Collection || !Pawn || !Pawn->IsLocallyControlled())
	{
		SetComponentTickEnabled(false);
	}
}

bool UMetropiaOccludedSilhouetteComponent::IsPointOccluded(const FVector& From, const FVector& To, FCollisionQueryParams Params) const
{
	// 위아래로 아주 얇은 수평 판(맵 전체를 덮는 천장 판 등)은 화면에서는 뒷면이라 안 보이지만 충돌은 있다.
	// 이런 판에 맞으면 그 판만 빼고 다시 쏜다. 벽은 세로로 두꺼워 여기에 걸리지 않는다.
	for (int32 Attempt = 0; Attempt < 4; ++Attempt)
	{
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, From, To, TraceChannel, Params))
		{
			return false;
		}
		const UPrimitiveComponent* HitComponent = Hit.GetComponent();
		const bool bThinHorizontal = HitComponent && HitComponent->Bounds.BoxExtent.Z < ThinSlabThickness && FMath::Abs(Hit.ImpactNormal.Z) > 0.7f;
		if (!bThinHorizontal)
		{
			return true;
		}
		Params.AddIgnoredComponent(HitComponent);
	}
	return true;
}

float UMetropiaOccludedSilhouetteComponent::MeasureOccludedRatio() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const APlayerController* PC = Character ? Cast<APlayerController>(Character->GetController()) : nullptr;
	const UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;
	UWorld* World = GetWorld();
	if (!PC || !PC->PlayerCameraManager || !Capsule || !World)
	{
		return 0.f;
	}

	const FVector CameraLocation = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Center = Capsule->GetComponentLocation();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float Radius = Capsule->GetScaledCapsuleRadius();

	// 카메라에서 본 좌우 방향 (수평)
	FVector Right = FVector::CrossProduct(FVector::UpVector, Center - CameraLocation).GetSafeNormal();
	if (Right.IsNearlyZero())
	{
		Right = FVector::RightVector;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(OccludedSilhouette), false, GetOwner());
	TArray<AActor*> Attached;
	GetOwner()->GetAttachedActors(Attached, true, true);
	Params.AddIgnoredActors(Attached);

	int32 Total = 0;
	int32 Blocked = 0;
	for (int32 Row = 0; Row < SampleRows; ++Row)
	{
		// 발목 위 ~ 머리 아래 (캡슐 끝의 둥근 부분은 뺀다)
		const float V = SampleRows > 1 ? FMath::Lerp(-0.85f, 0.85f, static_cast<float>(Row) / (SampleRows - 1)) : 0.f;
		for (int32 Col = 0; Col < SampleColumns; ++Col)
		{
			const float H = SampleColumns > 1 ? FMath::Lerp(-1.f, 1.f, static_cast<float>(Col) / (SampleColumns - 1)) : 0.f;
			const FVector Point = Center + FVector::UpVector * (V * HalfHeight) + Right * (H * Radius * HorizontalSpread);
			if (IsPointOccluded(CameraLocation, Point, Params))
			{
				++Blocked;
			}
			++Total;
		}
	}
	return Total > 0 ? static_cast<float>(Blocked) / Total : 0.f;
}

void UMetropiaOccludedSilhouetteComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float Target = MeasureOccludedRatio();
	CurrentAmount = FMath::FInterpTo(CurrentAmount, Target, DeltaTime, InterpSpeed);
	UKismetMaterialLibrary::SetScalarParameterValue(this, Collection, AmountParameterName, CurrentAmount);
}
