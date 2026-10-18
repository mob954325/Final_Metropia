#include "MetropiaCookingCoinRewardComponent.h"
#include "MetropiaCookingCoinAbsorberComponent.h"

#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "Metropia/Actor/Cooking/MetropiaCookingRewardCoin.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/Game/Cooking/MeropiaCookingGameMode.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"

UMetropiaCookingCoinRewardComponent::UMetropiaCookingCoinRewardComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	// 기본 연출 에셋을 참조해 블루프린트 편집 내용이 실제 서빙에도 적용되게 한다.
	static ConstructorHelpers::FClassFinder<AMetropiaCookingRewardCoin> DefaultCoin(TEXT("/Game/Blueprints/Cooking/BP_CookingRewardCoin"));
	CoinClass = DefaultCoin.Succeeded() ? DefaultCoin.Class.Get() : AMetropiaCookingRewardCoin::StaticClass();
}

int32 UMetropiaCookingCoinRewardComponent::SpawnSaleReward(int32 SalePrice, int32 CoinCount,
	FVector Origin, AActor* AttractionTarget)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !GetWorld())
	{
		return 0;
	}
	const int32 Total = FMath::Max(0, SalePrice);
	const int32 Count = FMath::Clamp(CoinCount, 0, 200);
	UMetropiaCookingCoinAbsorberComponent* Absorber = IsValid(AttractionTarget)
		? AttractionTarget->FindComponentByClass<UMetropiaCookingCoinAbsorberComponent>() : nullptr;
	if (Count == 0 || !CoinClass || !IsValid(Absorber) || AttractionTarget->IsActorBeingDestroyed())
	{
		CreditMoney(Total);
		return 0;
	}

	// 같은 주문의 모든 코인이 하나의 식별자를 공유한다. 부분 생성 실패로 보상이 먼저 지급되지 않게 전체 수를 등록한다.
	const FGuid RewardId = FGuid::NewGuid();
	PendingRewards.Add(RewardId, Total);
	PendingCoinCounts.Add(RewardId, Count);
	int32 Spawned = 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Angle = Index * 2.39996323f;
		const float Radius = FMath::Max(0.f, SpawnSpacing) * FMath::Sqrt(static_cast<float>(Index));
		const FVector Offset(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Index * 2.f);
		const FTransform Transform(FRotator::ZeroRotator, Origin + Offset);
		// 손님 캡슐 안에서 시작하는 연출이므로 생성 단계의 메시 겹침 검사로 취소하지 않는다.
		// 생성 후에는 기존 충돌 응답에 따라 손님을 무시하고 바닥과 정상적으로 물리 충돌한다.
		AMetropiaCookingRewardCoin* Coin = GetWorld()->SpawnActorDeferred<AMetropiaCookingRewardCoin>(
			CoinClass, Transform, GetOwner(), nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Coin)
		{
			Coin->InitializeReward(this, RewardId, Absorber);
			Coin->FinishSpawning(Transform);
		}
		if (IsValid(Coin) && !Coin->IsActorBeingDestroyed())
		{
			++Spawned;
		}
		else if (Coin)
		{
			// 생성 스크립트에서 제거된 코인도 종료 콜백과 중복되지 않게 처리한다.
			Coin->ReleaseUnabsorbedReward();
		}
		else
		{
			SettleCoinReward(RewardId, false);
		}
	}
	return Spawned;
}

int32 UMetropiaCookingCoinRewardComponent::CreditMoney(int32 Amount)
{
	if (Amount <= 0 || !GetOwner() || !GetOwner()->HasAuthority())
	{
		return 0;
	}
	if (AMeropiaCookingGameMode* GameMode = Cast<AMeropiaCookingGameMode>(GetOwner()))
	{
		const int32 Previous = GameMode->GetMoney();
		const int64 Total = static_cast<int64>(Previous) + Amount;
		GameMode->SetMoney(static_cast<int32>(FMath::Clamp<int64>(Total, 0, MAX_int32)));
		return GameMode->GetMoney() - Previous;
	}
	return 0;
}

int32 UMetropiaCookingCoinRewardComponent::SettleCoinReward(const FGuid& RewardId, bool bAbsorbed)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return 0;
	}
	int32* Remaining = PendingCoinCounts.Find(RewardId);
	if (!Remaining || (!bAbsorbed && --(*Remaining) > 0))
	{
		return 0;
	}
	PendingCoinCounts.Remove(RewardId);
	int32 Amount = 0;
	if (!PendingRewards.RemoveAndCopyValue(RewardId, Amount))
	{
		return 0;
	}
	// 알림 전에 주문을 제거해 이벤트 재진입과 나머지 코인에 의한 중복 지급을 방지한다.
	const int32 PaidAmount = CreditMoney(Amount);
	if (bAbsorbed && PaidAmount > 0)
	{
		UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_CoinGain, FVector::ZeroVector);
	}
	return PaidAmount;
}

int32 UMetropiaCookingCoinRewardComponent::GetPendingRewardMoney() const
{
	int64 Total = 0;
	for (const TPair<FGuid, int32>& Entry : PendingRewards)
	{
		Total += Entry.Value;
	}
	return static_cast<int32>(FMath::Min<int64>(Total, MAX_int32));
}

void UMetropiaCookingCoinRewardComponent::FlushPendingRewards()
{
	const int32 Total = GetPendingRewardMoney();
	PendingRewards.Empty();
	PendingCoinCounts.Empty();
	CreditMoney(Total);
}

void UMetropiaCookingCoinRewardComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FlushPendingRewards();
	Super::EndPlay(EndPlayReason);
}
