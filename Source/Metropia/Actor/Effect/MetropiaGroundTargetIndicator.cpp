#include "MetropiaGroundTargetIndicator.h"

#include "Components/DecalComponent.h"

AMetropiaGroundTargetIndicator::AMetropiaGroundTargetIndicator()
{
	// 위치는 어빌리티가 밀어 넣는다. 스스로 할 일이 없다.
	PrimaryActorTick.bCanEverTick = false;

	DecalComponent = CreateDefaultSubobject<UDecalComponent>(TEXT("DecalComponent"));
	SetRootComponent(DecalComponent);

	// 데칼은 기본이 +X 방향으로 투사된다. 바닥을 보게 하려면 아래로 눕혀야 한다.
	DecalComponent->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
}

void AMetropiaGroundTargetIndicator::SetTargetRadius(float InRadius)
{
	if (!DecalComponent)
	{
		return;
	}

	if (IsValid(CircleMaterial))
	{
		DecalComponent->SetDecalMaterial(CircleMaterial);
	}

	// DecalSize는 반지름이 아니라 박스의 절반 크기다. X가 투사 깊이, Y/Z가 원의 반지름이 된다.
	DecalComponent->DecalSize = FVector(ProjectionDepth, InRadius, InRadius);
	DecalComponent->MarkRenderStateDirty();
}

void AMetropiaGroundTargetIndicator::UpdateTargetLocation(const FVector& InLocation)
{
	SetActorLocation(InLocation);
}
