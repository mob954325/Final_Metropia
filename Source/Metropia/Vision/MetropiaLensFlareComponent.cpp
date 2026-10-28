#include "MetropiaLensFlareComponent.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/GameInstance/MetropiaMathLibrary.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"

DEFINE_LOG_CATEGORY(LogMetropiaLensFlare);

UMetropiaLensFlareComponent::UMetropiaLensFlareComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// 화면 진입을 계속 지켜봐야 하므로 처음부터 켜 둔다. 연출이 없을 때는 MPC를 건드리지 않는다.
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

float UMetropiaLensFlareComponent::ComputeFlareIntensity(float Elapsed, float RampUp, float Hold, float FadeOut)
{
	const float SafeRampUp = FMath::Max(0.f, RampUp);
	const float SafeHold = FMath::Max(0.f, Hold);
	const float SafeFadeOut = FMath::Max(0.f, FadeOut);

	if (Elapsed <= 0.f)
	{
		// 램프업이 없으면 첫 프레임부터 최대치다.
		return SafeRampUp > 0.f ? 0.f : 1.f;
	}

	if (Elapsed < SafeRampUp)
	{
		const float Alpha = Elapsed / SafeRampUp;
		// 선형으로 올리면 시작이 툭 튄다. 제곱으로 들어가면 "서서히"가 눈에 들어온다.
		return Alpha * Alpha;
	}

	if (Elapsed < SafeRampUp + SafeHold)
	{
		return 1.f;
	}

	const float FadeElapsed = Elapsed - SafeRampUp - SafeHold;
	if (SafeFadeOut <= 0.f || FadeElapsed >= SafeFadeOut)
	{
		return 0.f;
	}

	return 1.f - (FadeElapsed / SafeFadeOut);
}

bool UMetropiaLensFlareComponent::IsInsideNdc(const FVector2D& Ndc, float Margin)
{
	// 음수 여유는 화면 밖까지 인정하게 되므로 막는다. 1을 넘으면 어떤 위치도 통과하지 못한다.
	const float SafeMargin = FMath::Clamp(Margin, 0.f, 0.9f);
	const float Limit = 1.f - SafeMargin;

	return FMath::Abs(Ndc.X) <= Limit && FMath::Abs(Ndc.Y) <= Limit;
}

void UMetropiaLensFlareComponent::BeginPlay()
{
	Super::BeginPlay();

	// 뷰포트가 없는 곳에서는 화면 투영 자체가 불가능하다.
	if (GetNetMode() == NM_DedicatedServer)
	{
		SetComponentTickEnabled(false);
	}
}

void UMetropiaLensFlareComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                                FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsValid(LensFlareMPC))
	{
		return;
	}

	if (bFlareActive)
	{
		ElapsedSinceTrigger += DeltaTime;
		const float Intensity = ComputeFlareIntensity(ElapsedSinceTrigger, RampUpDuration, HoldDuration, FadeOutDuration);
		PushToCollection(Intensity);
		if (bLogDetection)
		{
			UE_LOG(LogMetropiaLensFlare, Warning, TEXT("[LensFlare] 재생중 t=%.2f 세기=%.3f uv=(%.2f, %.2f)"),
				ElapsedSinceTrigger, Intensity, CurrentScreenUV.X, CurrentScreenUV.Y);
		}

		if (Intensity <= 0.f && ElapsedSinceTrigger >= RampUpDuration + HoldDuration)
		{
			bFlareActive = false;
		}
	}

	if (!bAutoDetectEnemies)
	{
		// 트리거 박스로만 터뜨리는 기본 동작. 레벨 전체 검색을 하지 않는다.
		// 플레어가 끝났으면 다음 트리거까지 할 일이 없다. TriggerFlareAt이 다시 켠다. ( 261019 )
		if (!bFlareActive && UMetropiaMathLibrary::ArePlayerOptimizationsEnabled())
		{
			SetComponentTickEnabled(false);
		}
		return;
	}

	TimeUntilEnemyRefresh -= DeltaTime;
	if (TimeUntilEnemyRefresh <= 0.f)
	{
		TimeUntilEnemyRefresh = EnemyRefreshInterval;
		RefreshEnemyList();
	}

	TimeUntilNextScan -= DeltaTime;
	if (TimeUntilNextScan <= 0.f)
	{
		TimeUntilNextScan = ScanInterval;
		ScanForNewlyVisibleEnemies();
	}
}

void UMetropiaLensFlareComponent::TriggerFlareAt(FVector2D ScreenUV, float IntensityScale)
{
	CurrentScreenUV = FVector2D(FMath::Clamp(ScreenUV.X, 0.f, 1.f), FMath::Clamp(ScreenUV.Y, 0.f, 1.f));
	CurrentIntensityScale = FMath::Clamp(IntensityScale, 0.f, 1.f);
	ElapsedSinceTrigger = 0.f;
	bFlareActive = true;
	if (GetNetMode() != NM_DedicatedServer)
	{
		SetComponentTickEnabled(true);
	}

	// 첫 프레임부터 위치가 맞아야 플레어가 엉뚱한 데서 시작하지 않는다.
	PushToCollection(ComputeFlareIntensity(0.f, RampUpDuration, HoldDuration, FadeOutDuration));
}

void UMetropiaLensFlareComponent::TriggerFlareAtWorldLocation(FVector WorldLocation, float IntensityScale)
{
	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);

	FVector2D Ndc = FVector2D::ZeroVector;
	if (ProjectToNdc(PlayerController, WorldLocation, Ndc))
	{
		TriggerFlareAt(FVector2D(Ndc.X * 0.5f + 0.5f, 0.5f - Ndc.Y * 0.5f), IntensityScale);
		return;
	}

	// 카메라 뒤라 투영이 안 되면 화면 중앙에서 터뜨린다. 연출을 통째로 삼키는 것보다 낫다.
	TriggerFlareAt(FVector2D(0.5f, 0.5f), IntensityScale);
}

bool UMetropiaLensFlareComponent::IsActorOnScreen(const AActor* Target, FVector2D& OutScreenUV) const
{
	OutScreenUV = FVector2D(0.5f, 0.5f);
	if (!IsValid(Target))
	{
		return false;
	}

	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return false;
	}

	FVector2D Ndc = FVector2D::ZeroVector;
	if (!ProjectToNdc(PlayerController, Target->GetActorLocation(), Ndc))
	{
		return false;
	}

	if (!IsInsideNdc(Ndc, NdcMargin))
	{
		return false;
	}

	if (bRequireLineOfSight && !HasLineOfSight(Target))
	{
		return false;
	}

	OutScreenUV = FVector2D(Ndc.X * 0.5f + 0.5f, 0.5f - Ndc.Y * 0.5f);
	return true;
}

bool UMetropiaLensFlareComponent::HasSeenActor(const AActor* Target) const
{
	return IsValid(Target) && SeenEnemies.Contains(const_cast<AActor*>(Target));
}

void UMetropiaLensFlareComponent::MarkActorSeen(AActor* Target)
{
	if (IsValid(Target))
	{
		SeenEnemies.Add(Target);
	}
}

UMetropiaLensFlareComponent* UMetropiaLensFlareComponent::FindLocalPlayerLensFlare(const UObject* WorldContextObject)
{
	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(WorldContextObject, 0);
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return nullptr;
	}

	const APawn* Pawn = PlayerController->GetPawn();
	return IsValid(Pawn) ? Pawn->FindComponentByClass<UMetropiaLensFlareComponent>() : nullptr;
}

void UMetropiaLensFlareComponent::ResetSeenActors()
{
	SeenEnemies.Reset();
}

void UMetropiaLensFlareComponent::RefreshEnemyList()
{
	CachedEnemies.Reset();

	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(this, AMetropiaEnemyCharacterBase::StaticClass(), Found);
	CachedEnemies.Reserve(Found.Num());

	for (AActor* Actor : Found)
	{
		if (IsValid(Actor))
		{
			CachedEnemies.Add(Actor);
		}
	}
}

void UMetropiaLensFlareComponent::ScanForNewlyVisibleEnemies()
{
	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return;
	}

	int32 NumAlreadySeen = 0;
	int32 NumDead = 0;
	int32 NumBehindCamera = 0;
	int32 NumOutsideNdc = 0;
	int32 NumBlocked = 0;

	for (int32 Index = CachedEnemies.Num() - 1; Index >= 0; --Index)
	{
		AActor* Enemy = CachedEnemies[Index].Get();
		if (!IsValid(Enemy))
		{
			CachedEnemies.RemoveAtSwap(Index);
			continue;
		}

		// 풀에서 쉬는 적은 숨겨져 있다. 봤다고 치지 않고, 다시 나올 때 처음 보는 적으로 취급하도록 기록도 지운다. ( 261022 )
		if (const AMetropiaEnemyCharacterBase* PooledEnemy = Cast<AMetropiaEnemyCharacterBase>(Enemy);
			PooledEnemy && PooledEnemy->IsPooledIdle())
		{
			SeenEnemies.Remove(Enemy);
			++NumDead;
			continue;
		}

		if (SeenEnemies.Contains(Enemy))
		{
			++NumAlreadySeen;
			continue;
		}

		// 죽은 적을 처음 봤다고 눈뽕을 주면 이상하다.
		if (Enemy->Implements<UMetropiaCombatInterface>() && IMetropiaCombatInterface::Execute_IsDead(Enemy))
		{
			++NumDead;
			continue;
		}

		FVector2D Ndc = FVector2D::ZeroVector;
		if (!ProjectToNdc(PlayerController, Enemy->GetActorLocation(), Ndc))
		{
			++NumBehindCamera;
			continue;
		}

		if (!IsInsideNdc(Ndc, NdcMargin))
		{
			++NumOutsideNdc;
			continue;
		}

		if (bRequireLineOfSight && !HasLineOfSight(Enemy))
		{
			++NumBlocked;
			continue;
		}

		SeenEnemies.Add(Enemy);
		UE_LOG(LogMetropiaLensFlare, Log,
			TEXT("[LensFlare] 최초 화면 진입: %s ndc=(%.2f, %.2f) uv=(%.2f, %.2f)"),
			*GetNameSafe(Enemy), Ndc.X, Ndc.Y, Ndc.X * 0.5f + 0.5f, 0.5f - Ndc.Y * 0.5f);

		// NDC(-1~1, 위가 +1)를 머티리얼이 쓰는 UV(0~1, 위가 0)로 바꾼다.
		TriggerFlareAt(FVector2D(Ndc.X * 0.5f + 0.5f, 0.5f - Ndc.Y * 0.5f));

		// 같은 프레임에 여러 마리가 들어와도 연출은 하나만 시작한다. 나머지는 다음 검사에서 본다.
		return;
	}

	if (bLogDetection)
	{
		UE_LOG(LogMetropiaLensFlare, Warning,
			TEXT("[LensFlare] 검사: 후보=%d 이미봄=%d 죽음=%d 카메라뒤=%d 화면밖=%d 가려짐=%d mpc=%s"),
			CachedEnemies.Num(), NumAlreadySeen, NumDead, NumBehindCamera, NumOutsideNdc, NumBlocked,
			*GetNameSafe(LensFlareMPC));
	}
}

bool UMetropiaLensFlareComponent::ProjectToNdc(const APlayerController* PlayerController,
                                               const FVector& WorldLocation, FVector2D& OutNdc) const
{
	if (!IsValid(PlayerController))
	{
		return false;
	}

	int32 ViewportSizeX = 0;
	int32 ViewportSizeY = 0;
	PlayerController->GetViewportSize(ViewportSizeX, ViewportSizeY);
	if (ViewportSizeX <= 0 || ViewportSizeY <= 0)
	{
		return false;
	}

	FVector2D ScreenPosition = FVector2D::ZeroVector;
	// 카메라 뒤에 있으면 false를 돌려주므로 앞/뒤 판정을 따로 할 필요가 없다.
	if (!PlayerController->ProjectWorldLocationToScreen(WorldLocation, ScreenPosition, /*bPlayerViewportRelative=*/true))
	{
		return false;
	}

	OutNdc.X = (ScreenPosition.X / static_cast<float>(ViewportSizeX)) * 2.f - 1.f;
	OutNdc.Y = 1.f - (ScreenPosition.Y / static_cast<float>(ViewportSizeY)) * 2.f;
	return true;
}

bool UMetropiaLensFlareComponent::HasLineOfSight(const AActor* Target) const
{
	const AActor* Owner = GetOwner();
	const UWorld* World = GetWorld();
	if (!IsValid(Owner) || !IsValid(Target) || !World)
	{
		return false;
	}

	// 카메라가 아니라 캐릭터 눈높이에서 쏜다. 카메라에서 쏘면 천장에 막혀 전부 가려짐이 된다.
	const FVector Start = Owner->GetActorLocation() + FVector(0.f, 0.f, EyeHeightOffset);
	const FVector End = Target->GetActorLocation() + FVector(0.f, 0.f, TargetHeightOffset);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(MetropiaLensFlareLineOfSight), /*bTraceComplex=*/false);
	Params.AddIgnoredActor(Owner);
	Params.AddIgnoredActor(Target);

	FHitResult Hit;
	const bool bBlocked = World->LineTraceSingleByChannel(Hit, Start, End, TraceChannel, Params);

	if (bBlocked && bLogDetection)
	{
		UE_LOG(LogMetropiaLensFlare, Warning, TEXT("[LensFlare] 가려짐: %s <- %s"),
			*GetNameSafe(Target), *GetNameSafe(Hit.GetActor()));
	}

	return !bBlocked;
}

void UMetropiaLensFlareComponent::PushToCollection(float Intensity) const
{
	if (!IsValid(LensFlareMPC))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UKismetMaterialLibrary::SetScalarParameterValue(
		World, LensFlareMPC, IntensityParamName, Intensity * CurrentIntensityScale);
	UKismetMaterialLibrary::SetVectorParameterValue(
		World, LensFlareMPC, ScreenUVParamName,
		FLinearColor(CurrentScreenUV.X, CurrentScreenUV.Y, 0.f, 0.f));
}
