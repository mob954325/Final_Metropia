/*
* [260918] KAN-723 전투 카메라 데드존 신규 작성
*/

#include "MetropiaCameraDeadZoneComponent.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SpringArmComponent.h"

namespace MetropiaCameraDeadZone
{
	// 카메라가 이보다 더 수직에 가까우면 화면 세로 축을 바닥에 투영할 수 없다고 본다.
	// 투영 길이가 이 값 아래로 내려가면 방향이 수치적으로 불안정해져 화면이 홱 돈다.
	constexpr float MinScreenAxisLength = 0.05f;

	// 축 하나 분량의 데드존 이탈량.
	static float ComputeAxisOverflow(float Value, float HalfExtent)
	{
		const float SafeHalfExtent = FMath::Max(0.f, HalfExtent);
		if (Value > SafeHalfExtent)
		{
			return Value - SafeHalfExtent;
		}
		if (Value < -SafeHalfExtent)
		{
			return Value + SafeHalfExtent;
		}
		return 0.f;
	}
}

UMetropiaCameraDeadZoneComponent::UMetropiaCameraDeadZoneComponent()
{
	// 오프셋 계산은 캐릭터 Tick이 불러 준다. 컴포넌트가 따로 돌 이유가 없다.
	PrimaryComponentTick.bCanEverTick = false;
}

FVector2D UMetropiaCameraDeadZoneComponent::ComputeDeadZoneOverflow(const FVector2D& Delta, const FVector2D& HalfExtent)
{
	using namespace MetropiaCameraDeadZone;

	return FVector2D(
		ComputeAxisOverflow(Delta.X, HalfExtent.X),
		ComputeAxisOverflow(Delta.Y, HalfExtent.Y));
}

bool UMetropiaCameraDeadZoneComponent::ComputeScreenPlaneAxes(
	const FRotator& SpringArmWorldRotation, FVector& OutRight, FVector& OutUp)
{
	using namespace MetropiaCameraDeadZone;

	OutRight = FVector::ZeroVector;
	OutUp = FVector::ZeroVector;

	const FRotationMatrix RotationMatrix(SpringArmWorldRotation);

	// 화면 세로는 카메라 정면을 바닥에 눕힌 것이다. 수직 내려다보기에 가까우면 길이가 0에 수렴한다.
	FVector Up = RotationMatrix.GetUnitAxis(EAxis::X);
	Up.Z = 0.f;
	if (Up.SizeSquared() < FMath::Square(MinScreenAxisLength))
	{
		return false;
	}
	Up.Normalize();

	FVector Right = RotationMatrix.GetUnitAxis(EAxis::Y);
	Right.Z = 0.f;
	if (Right.SizeSquared() < FMath::Square(MinScreenAxisLength))
	{
		return false;
	}
	Right.Normalize();

	OutRight = Right;
	OutUp = Up;
	return true;
}

void UMetropiaCameraDeadZoneComponent::BeginPlay()
{
	Super::BeginPlay();

	// 시작 프레임에 앵커가 원점이면 카메라가 월드 원점에서 캐릭터로 날아온다.
	SnapAnchorToOwner();
}

void UMetropiaCameraDeadZoneComponent::SnapAnchorToOwner()
{
	const AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	AnchorLocation = Owner->GetActorLocation();
	bHasAnchor = true;
}

USpringArmComponent* UMetropiaCameraDeadZoneComponent::FindSpringArm()
{
	if (CachedSpringArm.IsValid())
	{
		return CachedSpringArm.Get();
	}

	const AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return nullptr;
	}

	// 카메라에서 위로 거슬러 올라가며 찾는다. 캐릭터의 조준 카메라 코드와 같은 방식이다.
	// 스프링암을 직접 FindComponentByClass로 잡지 않는 이유는, 미니맵 캡처용처럼
	// 화면과 무관한 스프링암이 같은 액터에 더 붙어 있을 수 있기 때문이다.
	if (UCameraComponent* CameraComponent = Owner->FindComponentByClass<UCameraComponent>())
	{
		for (USceneComponent* Parent = CameraComponent->GetAttachParent(); Parent; Parent = Parent->GetAttachParent())
		{
			if (USpringArmComponent* SpringArm = Cast<USpringArmComponent>(Parent))
			{
				CachedSpringArm = SpringArm;
				return SpringArm;
			}
		}
	}

	return nullptr;
}

FVector UMetropiaCameraDeadZoneComponent::UpdateAndGetCameraWorldOffset(float DeltaTime)
{
	const AActor* Owner = GetOwner();
	if (!bEnableDeadZone || !IsValid(Owner))
	{
		// 꺼진 동안 앵커를 계속 붙여 둬야, 다시 켠 순간 화면이 밀리지 않는다.
		SnapAnchorToOwner();
		return FVector::ZeroVector;
	}

	const USpringArmComponent* SpringArm = FindSpringArm();
	FVector ScreenRight = FVector::ZeroVector;
	FVector ScreenUp = FVector::ZeroVector;
	if (!SpringArm || !ComputeScreenPlaneAxes(SpringArm->GetComponentRotation(), ScreenRight, ScreenUp))
	{
		SnapAnchorToOwner();
		return FVector::ZeroVector;
	}

	const FVector OwnerLocation = Owner->GetActorLocation();
	if (!bHasAnchor)
	{
		AnchorLocation = OwnerLocation;
		bHasAnchor = true;
	}

	// 높이는 따라가지 않는다. 점프/낙하까지 늦게 따라가면 착지에서 화면이 미끄러져 보인다.
	AnchorLocation.Z = OwnerLocation.Z;

	const FVector AnchorToOwner = OwnerLocation - AnchorLocation;
	const FVector2D ScreenDelta(
		FVector::DotProduct(AnchorToOwner, ScreenRight),
		FVector::DotProduct(AnchorToOwner, ScreenUp));

	const FVector2D Overflow = ComputeDeadZoneOverflow(
		ScreenDelta, FVector2D(DeadZoneHalfWidth, DeadZoneHalfHeight));

	// 데드존 경계가 목표다. 캐릭터 위치가 아니다. 그래야 따라잡은 뒤 다시 멈춰 있는다.
	const FVector DesiredAnchor = AnchorLocation + ScreenRight * Overflow.X + ScreenUp * Overflow.Y;

	AnchorLocation = FollowSpeed > 0.f
		? FMath::VInterpTo(AnchorLocation, DesiredAnchor, DeltaTime, FollowSpeed)
		: DesiredAnchor;

	// 계속 달리면 보간이 목표를 못 따라잡아 거리가 계속 벌어진다. 여기서 상한을 건다.
	if (MaxAnchorDistance > 0.f)
	{
		const FVector OwnerToAnchor = AnchorLocation - OwnerLocation;
		const float Distance = OwnerToAnchor.Size();
		if (Distance > MaxAnchorDistance)
		{
			AnchorLocation = OwnerLocation + OwnerToAnchor * (MaxAnchorDistance / Distance);
		}
	}

	return AnchorLocation - OwnerLocation;
}
