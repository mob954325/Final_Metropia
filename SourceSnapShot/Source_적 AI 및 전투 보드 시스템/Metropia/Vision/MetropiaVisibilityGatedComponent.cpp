#include "MetropiaVisibilityGatedComponent.h"

#include "CollisionQueryParams.h"
#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyWidgetComponent.h"

UMetropiaVisibilityGatedComponent::UMetropiaVisibilityGatedComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UMetropiaVisibilityGatedComponent::BeginPlay()
{
	Super::BeginPlay();

	// 스폰 직후 첫 틱 전까지는 무조건 숨김 처리해 팝인을 막는다.
	ApplyVisibility(false);
}

void UMetropiaVisibilityGatedComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const bool bNewVisible = ComputeVisibility();
	if (bNewVisible != bIsVisible)
	{
		ApplyVisibility(bNewVisible);
		OnVisibilityChanged.Broadcast(bNewVisible);
	}
}

bool UMetropiaVisibilityGatedComponent::ShouldBeVisible(float DistanceSquared, float VisionRadiusSquared, bool bTraceBlocked, bool bWithinFieldOfView)
{
	if (DistanceSquared > VisionRadiusSquared)
	{
		return false;
	}

	if (bTraceBlocked)
	{
		return false;
	}

	return bWithinFieldOfView;
}

bool UMetropiaVisibilityGatedComponent::ComputeVisibility() const
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	APawn* ViewerPawn = CachedViewerPawn.Get();
	if (!IsValid(ViewerPawn))
	{
		const APlayerController* PlayerController = World->GetFirstPlayerController();
		ViewerPawn = IsValid(PlayerController) ? PlayerController->GetPawn() : nullptr;
		CachedViewerPawn = ViewerPawn;
	}

	if (!IsValid(ViewerPawn))
	{
		return false;
	}

	const FVector ViewerLocation = ViewerPawn->GetActorLocation() + FVector(0.f, 0.f, EyeHeightOffset);
	const FVector TargetLocation = Owner->GetActorLocation() + FVector(0.f, 0.f, TargetHeightOffset);
	const float DistanceSquared = FVector::DistSquared(ViewerLocation, TargetLocation);
	const float VisionRadiusSquared = FMath::Square(VisionRadius);

	if (DistanceSquared > VisionRadiusSquared)
	{
		return false;
	}

	// 뷰어와 타겟이 XY 평면상 사실상 같은 위치면 방향 벡터가 정의되지 않으므로(0벡터 정규화) 각도 체크를 건너뛴다.
	// 3D 거리(DistanceSquared)는 EyeHeightOffset/TargetHeightOffset 차이 때문에 XY가 겹쳐도 0이 되지 않으므로,
	// 반드시 평면(XY) 거리로 따로 판정해야 한다.
	constexpr float MinPlanarDistanceSquaredForAngleCheck = 1.0f;
	const FVector ToTarget2DRaw(TargetLocation.X - ViewerLocation.X, TargetLocation.Y - ViewerLocation.Y, 0.f);
	bool bWithinFieldOfView = true;
	if (ToTarget2DRaw.SizeSquared() > MinPlanarDistanceSquaredForAngleCheck)
	{
		const FVector ViewerForward2D = FVector(ViewerPawn->GetActorForwardVector().X, ViewerPawn->GetActorForwardVector().Y, 0.f).GetSafeNormal();
		const FVector ToTarget2D = ToTarget2DRaw.GetSafeNormal();
		const float CosAngle = FVector::DotProduct(ViewerForward2D, ToTarget2D);
		const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(FieldOfViewHalfAngleDegrees));
		bWithinFieldOfView = CosAngle >= CosHalfAngle;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaVisibilityGated), false);
	QueryParams.AddIgnoredActor(Owner);
	QueryParams.AddIgnoredActor(ViewerPawn);

	FHitResult HitResult;
	const bool bTraceBlocked = World->LineTraceSingleByChannel(HitResult, ViewerLocation, TargetLocation, TraceChannel, QueryParams);

	return ShouldBeVisible(DistanceSquared, VisionRadiusSquared, bTraceBlocked, bWithinFieldOfView);
}

void UMetropiaVisibilityGatedComponent::ApplyVisibility(bool bVisible)
{
	bIsVisible = bVisible;

	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	TArray<UMeshComponent*> MeshComponents;
	Owner->GetComponents<UMeshComponent>(MeshComponents);
	for (UMeshComponent* MeshComponent : MeshComponents)
	{
		if (IsValid(MeshComponent))
		{
			MeshComponent->SetVisibility(bVisible);
		}
	}

	if (bManageWidgetVisibility)
	{
		if (UMetropiaEnemyWidgetComponent* WidgetComponent = Owner->FindComponentByClass<UMetropiaEnemyWidgetComponent>())
		{
			if (bVisible)
			{
				WidgetComponent->ShowWidget();
			}
			else
			{
				WidgetComponent->HiddenWidget();
			}
		}
	}
}
