/*
* [261026] 시야각 반각을 컴포넌트의 유효값(덮어쓰기 포함)으로 읽도록 변경
* @date 2026-10-26
*/
/*
* [260722] 시야 게이팅이 위젯 컴포넌트까지 SetVisibility(false)로 꺼서 NativeDestruct→델리게이트 해제가 터지던 문제 수정
*/

#include "MetropiaVisibilityGatedComponent.h"

#include "CollisionQueryParams.h"
#include "Components/MeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Components/Character/Enemy/MetropiaEnemyWidgetComponent.h"
#include "Metropia/Vision/MetropiaVisionVignetteComponent.h"

namespace
{
	// 뷰어에 UMetropiaVisionVignetteComponent가 없을 때만 쓰이는 안전용 기본값.
	// 실제 튜닝 값은 항상 UMetropiaVisionVignetteComponent(플레이어)가 단일 소스로 갖고 있다 -
	// 화면 비네트와 이 게이팅 로직이 서로 다른 값을 갖고 어긋나는 걸 막기 위함이다.
	constexpr float DefaultFieldOfViewHalfAngleDegrees = 60.f;
	constexpr float DefaultCloseRangeAlwaysVisibleRadius = 150.f;
}

UMetropiaVisibilityGatedComponent::UMetropiaVisibilityGatedComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// 매 프레임 할 필요가 없는 판정이다. 실제 주기는 BeginPlay에서 VisibilityCheckInterval로 맞춘다.
	PrimaryComponentTick.TickInterval = 0.1f;
}

void UMetropiaVisibilityGatedComponent::BeginPlay()
{
	Super::BeginPlay();

	// 스폰 직후 첫 틱 전까지는 무조건 숨김 처리해 팝인을 막는다.
	ApplyVisibility(false);

	// 적 한 마리당 라인 트레이스가 매 프레임 나가던 것을 주기 판정으로 바꾼다. ( 260917 : KAN-713 )
	// 0 이하면 예전처럼 매 프레임 한다.
	PrimaryComponentTick.TickInterval = FMath::Max(0.f, VisibilityCheckInterval);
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

void UMetropiaVisibilityGatedComponent::SetGatingActive(bool bActive)
{
	SetComponentTickEnabled(bActive);
	if (bActive)
	{
		// BeginPlay와 같다. 스폰 직후 첫 판정 전까지는 숨겨서 팝인을 막는다.
		ApplyVisibility(false);
	}
}

bool UMetropiaVisibilityGatedComponent::IsCurrentlyVisible() const
{
	// 외부에서 캐릭터가 비활성화 되었는지 확인하기 위해 추가. (260920 : 이성호)
	return bIsVisible;	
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
		// 뷰어가 바뀌었으니 비네트 컴포넌트도 다시 찾아야 한다.
		CachedVignetteComponent.Reset();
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

	// 시야각 반각/근접 항상보임 반경은 뷰어(플레이어)의 UMetropiaVisionVignetteComponent를 단일 소스로 읽는다.
	// 화면 비네트(MPC_Vision)도 같은 컴포넌트의 같은 값을 매 틱 전달받으므로, 둘 중 하나만 바꿔서
	// 화면에 보이는 부채꼴/근접원과 실제 가시성 게이팅이 서로 어긋나는 일이 생기지 않는다.
	float EffectiveFieldOfViewHalfAngleDegrees = DefaultFieldOfViewHalfAngleDegrees;
	float EffectiveCloseRangeAlwaysVisibleRadius = DefaultCloseRangeAlwaysVisibleRadius;
	// 부채꼴 꼭지점도 같은 단일 소스에서 읽는다. 컴포넌트가 없으면 기존과 동일하게 뷰어 위치를 쓴다.
	FVector ConeApexLocation = ViewerLocation;
	// 매 판정마다 FindComponentByClass를 부르면 적 수만큼 플레이어의 컴포넌트 목록을
	// 선형 탐색하게 된다. 뷰어가 바뀔 때만 다시 찾는다. ( 260917 : KAN-713 )
	if (!CachedVignetteComponent.IsValid())
	{
		CachedVignetteComponent = ViewerPawn->FindComponentByClass<UMetropiaVisionVignetteComponent>();
	}

	if (const UMetropiaVisionVignetteComponent* VignetteComponent = CachedVignetteComponent.Get())
	{
		// 열차 탑승 연출 등으로 덮어쓴 시야각도 화면 비네트와 같은 유효값으로 읽는다.
		EffectiveFieldOfViewHalfAngleDegrees = VignetteComponent->GetEffectiveFieldOfViewHalfAngleDegrees();
		EffectiveCloseRangeAlwaysVisibleRadius = VignetteComponent->CloseRangeAlwaysVisibleRadius;
		ConeApexLocation = VignetteComponent->GetConeApexLocation();
	}

	// EffectiveCloseRangeAlwaysVisibleRadius(XY 평면 기준) 안이면 각도와 무관하게 항상 시야각 안으로 취급한다.
	// 캐릭터 바로 옆/뒤는 부채꼴 밖이라도 항상 보여야 하고, 뷰어와 타겟이 사실상 같은 위치일 때
	// 방향 벡터가 정의되지 않는(0벡터 정규화) 문제도 이걸로 함께 해결된다. 3D 거리(DistanceSquared)는
	// EyeHeightOffset/TargetHeightOffset 차이 때문에 XY가 겹쳐도 0이 되지 않으므로, 반드시 평면(XY)
	// 거리로 따로 판정해야 한다.
	const FVector ToTarget2DRaw(TargetLocation.X - ViewerLocation.X, TargetLocation.Y - ViewerLocation.Y, 0.f);
	bool bWithinFieldOfView = true;
	if (ToTarget2DRaw.SizeSquared() > FMath::Square(EffectiveCloseRangeAlwaysVisibleRadius))
	{
		// 각도만 꼭지점(ConeApexLocation) 기준으로 잰다. 근접 항상보임 반경은 위 ToTarget2DRaw처럼
		// 뷰어 위치 기준을 유지해야 한다 - 꼭지점을 뒤로 물리면 근접원까지 뒤로 밀려 정면 근거리가
		// 비어버린다. 화면 비네트도 InnerRadius는 PlayerLocation을, 각도 항만 ConeApex를 쓰므로
		// 양쪽 판정이 서로 일치한다.
		const FVector ToTargetFromApex2DRaw(TargetLocation.X - ConeApexLocation.X, TargetLocation.Y - ConeApexLocation.Y, 0.f);
		if (ToTargetFromApex2DRaw.IsNearlyZero())
		{
			// 타겟이 꼭지점과 사실상 같은 지점이면 방향이 정의되지 않는다(0벡터 정규화). 부채꼴 안으로 본다.
			bWithinFieldOfView = true;
		}
		else
		{
			const FVector ViewerForward2D = FVector(ViewerPawn->GetActorForwardVector().X, ViewerPawn->GetActorForwardVector().Y, 0.f).GetSafeNormal();
			const FVector ToTarget2D = ToTargetFromApex2DRaw.GetSafeNormal();
			const float CosAngle = FVector::DotProduct(ViewerForward2D, ToTarget2D);
			const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(EffectiveFieldOfViewHalfAngleDegrees));
			bWithinFieldOfView = CosAngle >= CosHalfAngle;
		}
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
		// 위젯 컴포넌트는 아래 ShowWidget/HiddenWidget이 내부 위젯을 Collapsed로 담당한다.
		// 여기서 SetVisibility(false)로 끄면 스크린스페이스 위젯이 뷰포트에서 제거되며
		// NativeDestruct→UnbindAttributeDelegates가 호출돼 체력 갱신 이벤트가 끊긴다.
		if (Cast<UWidgetComponent>(MeshComponent))
		{
			continue;
		}
		
		// 해당 메시 컴포넌트가 무시 대상인지 확인한다.
		if (MeshComponent->ComponentHasTag(TEXT("IgnoreVisibilityGating")))
		{
			continue;
		}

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
