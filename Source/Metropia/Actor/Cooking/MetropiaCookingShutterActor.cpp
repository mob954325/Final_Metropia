/*
* [261021] 가게 셔터 액터 추가. 활성/비활성에 따라 메시 렌더링과 충돌을 함께 전환
* [261021] BeginPlay 초기화 제거. 시작 시 상태는 손님 스포너가 BeginPlay에서 정한다
* @date 2026-10-21
*/

#include "MetropiaCookingShutterActor.h"

#include "Components/StaticMeshComponent.h"

AMetropiaCookingShutterActor::AMetropiaCookingShutterActor()
{
	PrimaryActorTick.bCanEverTick = false;

	ShutterMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShutterMesh"));
	RootComponent = ShutterMesh;
	// 영업 중에만 비활성화되는 셔터라 충돌을 바꿀 때마다 네비메시를 갱신하지 않는다.
	ShutterMesh->SetCanEverAffectNavigation(false);
}

void AMetropiaCookingShutterActor::SetShutterActive(bool bActive)
{
	bShutterActive = bActive;

	if (!IsValid(ShutterMesh))
	{
		return;
	}

	ShutterMesh->SetHiddenInGame(!bActive);
	ShutterMesh->SetCollisionEnabled(bActive ? ActiveCollisionEnabled.GetValue() : ECollisionEnabled::NoCollision);
}
