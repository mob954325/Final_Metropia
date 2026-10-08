#include "MetropiaMagneticFieldActor.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "GameFramework/GameStateBase.h"
#include "Metropia/Player/Dungeon/MetropiaDungeonPlayerState.h"
#include "Net/UnrealNetwork.h"

AMetropiaMagneticFieldActor::AMetropiaMagneticFieldActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	
	// 기본 페이즈 값
	RadiusList = {
		50000.0f,
		30000.0f,
		18000.0f,
		9000.0f,
		4000.0f,
		1500.0f
	};

	WaitTimeList = {
		60.0f,
		45.0f,
		30.0f,
		20.0f,
		10.0f
	};

	ShrinkTimeList = {
		120.0f,
		90.0f,
		60.0f,
		45.0f,
		30.0f
	};

	DamageList = {
		1.0f,
		2.0f,
		4.0f,
		8.0f,
		12.0f
	};
}

void AMetropiaMagneticFieldActor::BeginPlay()
{
	Super::BeginPlay();
	
	if (!HasAuthority())
	{
		return;
	}

	CurrentCenter = GetActorLocation();

	if (RadiusList.Num() > 0)
	{
		CurrentRadius = RadiusList[0];
	}

	StartPhase();

	GetWorldTimerManager().SetTimer(
		DamageTimerHandle,
		this,
		&AMetropiaMagneticFieldActor::CheckPlayersOutsideZone,
		DamageCheckInterval,
		true
	);
}

void AMetropiaMagneticFieldActor::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AMetropiaMagneticFieldActor, CurrentCenter);
	DOREPLIFETIME(AMetropiaMagneticFieldActor, CurrentRadius);
}

void AMetropiaMagneticFieldActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	if (!HasAuthority())
	{
		return;
	}
	
	if (ZoneState == EZoneState::Waiting)
	{
		PhaseElapsedTime += DeltaTime; // 페이즈 대기

		if (WaitTimeList.IsValidIndex(PhaseIndex) &&
			PhaseElapsedTime >= WaitTimeList[PhaseIndex])
		{
			StartShrink(); 
		}
	}
	else if (ZoneState == EZoneState::Shrinking)
	{
		UpdateShrink(DeltaTime);
	}
}

void AMetropiaMagneticFieldActor::OnRep_CurrentCenter()
{
}

void AMetropiaMagneticFieldActor::OnRep_CurrnetRadius()
{
}

/**
 * @brief 다음 원을 계산하고 대기 상태가 된다.
 * @authors 이성호
 */
void AMetropiaMagneticFieldActor::StartPhase()
{
	// 리스트 인덱스 확인
	if (!RadiusList.IsValidIndex(PhaseIndex + 1))
	{
		ZoneState = EZoneState::Finished;
		return;
	}

	PhaseElapsedTime = 0.0f;
	ZoneState = EZoneState::Waiting;

	TargetRadius = RadiusList[PhaseIndex + 1];

	CalculateNextZone();
}

/**
 * @brief 상태를 Shrinking(축소)로 만들고 중앙 위치와 범위
 * @authors 
 */
void AMetropiaMagneticFieldActor::StartShrink()
{
	StartCenter = CurrentCenter;
	StartRadius = CurrentRadius;

	PhaseElapsedTime = 0.0f;
	ZoneState = EZoneState::Shrinking;	
}

/**
 * @brief 축소가 완료되었을 때 호출한다. 다음페이즈로 이동하는 함수
 * @authors 이성호
 */
void AMetropiaMagneticFieldActor::FinishShrink()
{
	CurrentCenter = TargetCenter;
	CurrentRadius = TargetRadius;

	PhaseIndex++;

	StartPhase();
}

/**
 * @brief 현재 원을 기준으로 랜덤한 방향으로 중앙 값을 설정하는 함수
 * @authors 이성호
 */
void AMetropiaMagneticFieldActor::CalculateNextZone()
{
	const float MaxOffsetDistance = CurrentRadius - TargetRadius;

	const float RandomAngle = FMath::RandRange(0.0f, 360.0f);
	const float RandomDistance = FMath::RandRange(0.0f, MaxOffsetDistance);

	const float Radian = FMath::DegreesToRadians(RandomAngle);

	FVector Offset;
	Offset.X = FMath::Cos(Radian) * RandomDistance;
	Offset.Y = FMath::Sin(Radian) * RandomDistance;
	Offset.Z = 0.0f;

	TargetCenter = CurrentCenter + Offset;
}

/**
 * @brief 자기장 범위 업데이트 함수 ( 매 tick마다 실행 )
 * @authors 이성호
 */
void AMetropiaMagneticFieldActor::UpdateShrink(float DeltaTime)
{
	if (!ShrinkTimeList.IsValidIndex(PhaseIndex))
	{
		FinishShrink();
		return;
	}

	PhaseElapsedTime += DeltaTime;

	const float ShrinkTime = ShrinkTimeList[PhaseIndex];

	const float Alpha = FMath::Clamp(
		PhaseElapsedTime / ShrinkTime,
		0.0f,
		1.0f
	);

	CurrentCenter = FMath::Lerp(StartCenter, TargetCenter, Alpha);
	CurrentRadius = FMath::Lerp(StartRadius, TargetRadius, Alpha);

	SetActorLocation(CurrentCenter);

	if (Alpha >= 1.0f)
	{
		FinishShrink();
	}
}

/**
 * @brief 모든 플레이어를 확인해서 범위 안에 있는지 확인하는 함수
 * @authors 이성호
 */
void AMetropiaMagneticFieldActor::CheckPlayersOutsideZone()
{
	// 서버에서만 데미지 적용
	if (!HasAuthority())
	{
		return;
	}

	if (!MagneticDamageEffectClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaMagneticFieldActor::CheckPlayersOutsideZone MagneticDamageEffectClass is nullptr"));
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaMagneticFieldActor::CheckPlayersOutsideZone World is nullptr"));
		return;
	}

	AGameStateBase* GameState = World->GetGameState();
	if (!GameState)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaMagneticFieldActor::CheckPlayersOutsideZone GameState is nullptr"));
		return;
	}

	// 플레이어에게 GE 적용하기
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (!IsValid(PlayerState))
		{
			UE_LOG(LogTemp, Error, TEXT("AMetropiaMagneticFieldActor::CheckPlayersOutsideZone PlayerState is nullptr"));
			continue;
		}
		
		AMetropiaDungeonPlayerState* dungeonPS = Cast<AMetropiaDungeonPlayerState>(PlayerState);
		if (!dungeonPS)
		{
			UE_LOG(LogTemp, Error, TEXT("AMetropiaMagneticFieldActor::CheckPlayersOutsideZone dungeon player state is nullptr"));
			continue;
		}

		AActor* Pawn = PlayerState->GetPawn();
		if (!IsValid(Pawn))
		{
			UE_LOG(LogTemp, Error, TEXT("AMetropiaMagneticFieldActor::CheckPlayersOutsideZone Pawn is nullptr"));
			continue;
		}
		
		const bool bOutside = IsOutsideZone(Pawn->GetActorLocation());

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("MagneticField | Player=%s | Outside=%s"),
			*Pawn->GetName(),
			bOutside ? TEXT("true") : TEXT("false")
		);

		UE_LOG(LogTemp, Warning, TEXT("Player position : %f, %f, %f"), Pawn->GetActorLocation().X, Pawn->GetActorLocation().Y, Pawn->GetActorLocation().Z);
		if (bOutside)
		{
			SetMagneticDamage(Pawn);
		}
		else
		{
			RemoveMagneticDamage(Pawn);
		}
	}	
}

/**
 * @brief Effect 적용 클래스
 * @authors 이성호
 */
void AMetropiaMagneticFieldActor::SetMagneticDamage(AActor* actor)
{
	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(actor);
	if (!IsValid(AbilitySystemComponent))
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaMagneticFieldActor::CheckPlayersOutsideZone AbilitySystemComponent is nullptr"));
		return;
	}
	
	const TWeakObjectPtr<UAbilitySystemComponent> AbilitySystemComponentKey = AbilitySystemComponent;
	if (FActiveGameplayEffectHandle* ExistingEffectHandle = MagneticDamageEffectHandles.Find(AbilitySystemComponentKey))
	{
		if (ExistingEffectHandle->IsValid())
		{
			AbilitySystemComponent->RemoveActiveGameplayEffect(*ExistingEffectHandle);
		}

		MagneticDamageEffectHandles.Remove(AbilitySystemComponentKey);
	}

	FGameplayEffectContextHandle ContextHandle = AbilitySystemComponent->MakeEffectContext();
	ContextHandle.AddSourceObject(this);

	const FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(MagneticDamageEffectClass, 1.f, ContextHandle);
	if (!SpecHandle.IsValid())
	{
		return;
	}

	// Effect 적용
	const FActiveGameplayEffectHandle ActiveEffectHandle =
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	if (ActiveEffectHandle.IsValid())
	{
		MagneticDamageEffectHandles.Add(AbilitySystemComponentKey, ActiveEffectHandle);
	}
}

/**
 * @brief 등록된 데미지 이펙트 중 찾는 액터와 동일한 owner를 찾아서 제거한다.
 * @authors 이성호
 * @param actor 찾는 대상 액터
 */
void AMetropiaMagneticFieldActor::RemoveMagneticDamage(AActor* actor)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!IsValid(actor))
	{
		return;
	}

	// ASC 획득
	UAbilitySystemComponent* AbilitySystemComponent =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(actor);

	if (!IsValid(AbilitySystemComponent))
	{
		UE_LOG(LogTemp, Warning, TEXT("RemoveMagneticDamage ASC is nullptr"));
		return;
	}

	const TWeakObjectPtr<UAbilitySystemComponent> AbilitySystemComponentKey = AbilitySystemComponent;

	// 등록된 ASC 찾아서 제거
	if (FActiveGameplayEffectHandle* ExistingEffectHandle =
		MagneticDamageEffectHandles.Find(AbilitySystemComponentKey))
	{
		if (ExistingEffectHandle->IsValid())
		{
			AbilitySystemComponent->RemoveActiveGameplayEffect(*ExistingEffectHandle);
		}

		MagneticDamageEffectHandles.Remove(AbilitySystemComponentKey);
	}
}

/**
 * @brief 원 범위에 벗어났는지 확인하는 함수
 * @authors 이성호
 * @param ActorLocation 위치를 확인할 엑터 위치
 * @return 원에 포함되어있으면 false아니면 true
 */
bool AMetropiaMagneticFieldActor::IsOutsideZone(const FVector& ActorLocation) const
{
	const FVector2D ActorPos2D(ActorLocation.X, ActorLocation.Y);
	const FVector2D Center2D(CurrentCenter.X, CurrentCenter.Y);

	const float Distance = FVector2D::Distance(ActorPos2D, Center2D);
	const bool bOutside = Distance > CurrentRadius;

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("ZoneCheck | ActorXY=(%.1f, %.1f), CenterXY=(%.1f, %.1f), Distance=%.1f, Radius=%.1f, Outside=%s"),
		ActorPos2D.X,
		ActorPos2D.Y,
		Center2D.X,
		Center2D.Y,
		Distance,
		CurrentRadius,
		bOutside ? TEXT("true") : TEXT("false")
	);

	return bOutside;
}