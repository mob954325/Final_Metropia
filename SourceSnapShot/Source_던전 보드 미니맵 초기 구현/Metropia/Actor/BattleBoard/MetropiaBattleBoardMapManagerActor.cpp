#include "MetropiaBattleBoardMapManagerActor.h"

#include "MetropiaBattleBoardPlatformActor.h"
#include "Kismet/GameplayStatics.h"

AMetropiaBattleBoardMapManagerActor::AMetropiaBattleBoardMapManagerActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMetropiaBattleBoardMapManagerActor::BeginPlay()
{
	Super::BeginPlay();	
	
	EnsureInitialized();
}

void AMetropiaBattleBoardMapManagerActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

/** 
 * @brief 수집한 플랫폼 엑터 중 랜덤한 위치 값을 반환하는 함수
 * @details type 중 한 개 선택 후 플랫폼 중 한 개를 선택하여 ActorLocation 값을 반환한다.
 * @param outType 랜덤 지정된 플랫폼 엑터의 지하철 선 타입
 * @param outPlatform 지정된 플랫폼 엑터
 * @return 스폰할 위치
 */
FVector AMetropiaBattleBoardMapManagerActor::GetRandomSpawnLocation(EStationLineType& outType, AMetropiaBattleBoardPlatformActor*& outPlatform)
{
	// 유효한 지하철 선만 수집
	TArray<const FStationPlatformArray*> validLines;
	validLines.Reserve(platformMap.Num());

	for (const TPair<EStationLineType, FStationPlatformArray>& pair : platformMap)
	{
		const FStationPlatformArray& platformArray = pair.Value;

		if (platformArray.Platforms.Num() > 0)
		{
			validLines.Add(&platformArray);
		}
	}

	// 스폰 가능한 선이 없으면 매니저 위치 반환
	if (validLines.Num() == 0)
	{
		return GetActorLocation();
	}

	// 지하철 선 결정
	const int32 randomLineIndex = FMath::RandRange(0, validLines.Num() - 1);
	outType = static_cast<EStationLineType>(randomLineIndex);
	const FStationPlatformArray* selectedLine = validLines[randomLineIndex];

	// 해당 선의 역 결정
	TArray<AMetropiaBattleBoardPlatformActor*> validPlatforms;

	for (AMetropiaBattleBoardPlatformActor* platformActor : selectedLine->Platforms)
	{
		if (IsValid(platformActor))
		{
			validPlatforms.Add(platformActor);
		}
	}

	// 유효한 플랫폼 액터가 없으면 매니저 위치 반환
	if (validPlatforms.Num() == 0)
	{
		return GetActorLocation();
	}

	const int32 randomPlatformIndex = FMath::RandRange(0, validPlatforms.Num() - 1);
	outPlatform = validPlatforms[randomPlatformIndex];

	FVector resultLocation = outPlatform->GetActorLocation();
	resultLocation.Z = resultLocation.Z + 200.f;
	
	return resultLocation;
}

void AMetropiaBattleBoardMapManagerActor::EnsureInitialized()
{
	if (!bEnsureInitialized)
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClass(
			GetWorld(),
			AMetropiaBattleBoardPlatformActor::StaticClass(),
			FoundActors
		);

		for (AActor* Actor : FoundActors)
		{
			AMetropiaBattleBoardPlatformActor* Platform = Cast<AMetropiaBattleBoardPlatformActor>(Actor);
			RegisterPlatform(Platform);
		}
		
		bEnsureInitialized = true;
	}
}

void AMetropiaBattleBoardMapManagerActor::RegisterPlatform(AMetropiaBattleBoardPlatformActor* platform)
{
	if (!IsValid(platform))
	{
		return;
	}

	EStationLineType Type = platform->StationLineType;

	platformMap.FindOrAdd(Type).Platforms.Add(platform);
}
