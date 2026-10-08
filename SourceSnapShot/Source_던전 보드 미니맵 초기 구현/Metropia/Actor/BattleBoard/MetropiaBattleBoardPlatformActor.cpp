#include "MetropiaBattleBoardPlatformActor.h"

#include "Debug/DebugDrawComponent.h"

AMetropiaBattleBoardPlatformActor::AMetropiaBattleBoardPlatformActor()
{
	PrimaryActorTick.bCanEverTick = true;
	
	// 에디터 뷰포트에서도 Tick이 돌 수 있도록 설정
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void AMetropiaBattleBoardPlatformActor::BeginPlay()
{
	Super::BeginPlay();
	
}

void AMetropiaBattleBoardPlatformActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	// 가독성을 위한 선 표시
	DrawConnectedPlatforms(ConnectedPlatformActors, FColor::Green);
}

void AMetropiaBattleBoardPlatformActor::SetMiniMapNodeActor(AMetropiaBattleBoardMapNodeActor* nodeActor)
{
	miniMapNodeActor = nodeActor;
}

AMetropiaBattleBoardMapNodeActor* AMetropiaBattleBoardPlatformActor::GetMiniMapNodeActor()
{
	return miniMapNodeActor;
}

#if WITH_EDITOR
bool AMetropiaBattleBoardPlatformActor::ShouldTickIfViewportsOnly() const
{
	return true;
}
#endif

void AMetropiaBattleBoardPlatformActor::DrawConnectedPlatforms(TArray<TObjectPtr<AMetropiaBattleBoardPlatformActor>>& connectedPlatforms, FColor lineColor)
{
	if (connectedPlatforms.IsEmpty())
	{
		return;
	}
	
	// 월드가 없으면 처리하지 않음
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 현재 액터 위치
	const FVector StartLocation = GetActorLocation();

	// 연결된 플랫폼 액터들을 순회
	for (const TObjectPtr<AMetropiaBattleBoardPlatformActor>& NextPlatformActor : connectedPlatforms)
	{
		if (!IsValid(NextPlatformActor))
		{
			continue;
		}

		const FVector EndLocation = NextPlatformActor->GetActorLocation();

		const FVector Direction = EndLocation - StartLocation;
		if (Direction.IsNearlyZero())
		{
			continue;
		}

		const FVector Forward = Direction.GetSafeNormal();

		// 기본 연결 선
		DrawDebugLine(
			World,
			StartLocation,
			EndLocation,
			lineColor,
			false,
			0.0f,
			0,
			5.0f
		);

		// 도착 지점 표시
		DrawDebugSphere(
			World,
			EndLocation,
			20.0f,
			12,
			FColor::Yellow,
			false,
			0.0f,
			0,
			1.5f
		);

		// 연결선 중간 지점들에 NextPlatformActor 방향을 나타내는 꺾쇠(>) 모양 3개 표시
		const int32 ArrowCount = 3;
		const float ArrowLength = 60.0f;
		const float ArrowAngleDegree = 35.0f;

		const FVector LeftWingDirection =
			Forward.RotateAngleAxis(180.0f - ArrowAngleDegree, FVector::UpVector);

		const FVector RightWingDirection =
			Forward.RotateAngleAxis(180.0f + ArrowAngleDegree, FVector::UpVector);

		
		float pos[4] = { 0.0f, 0.4f, 0.5f, 0.6f };
		for (int32 ArrowIndex = 1; ArrowIndex <= ArrowCount; ++ArrowIndex)
		{
			const float Alpha = pos[ArrowIndex];

			const FVector ArrowTipLocation = FMath::Lerp(
				StartLocation,
				EndLocation,
				Alpha
			);

			const FVector LeftWingEnd =
				ArrowTipLocation + LeftWingDirection * ArrowLength;

			const FVector RightWingEnd =
				ArrowTipLocation + RightWingDirection * ArrowLength;

			DrawDebugLine(
				World,
				ArrowTipLocation,
				LeftWingEnd,
				lineColor,
				false,
				0.0f,
				0,
				5.0f
			);

			DrawDebugLine(
				World,
				ArrowTipLocation,
				RightWingEnd,
				lineColor,
				false,
				0.0f,
				0,
				5.0f
			);
		}
	}
}