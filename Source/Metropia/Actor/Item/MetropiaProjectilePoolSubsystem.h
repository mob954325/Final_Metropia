/**
 * @class : 플레이어 투사체를 다시 쓰는 풀 UMetropiaProjectilePoolSubsystem
 * @authors : 이창진
 */

/*
* [261020] 발사마다 투사체 액터를 만들고 지우던 것을 재사용으로 바꾼다.
*          미니건/샷건은 초당 수십 발이라 액터·컴포넌트·나이아가라 생성과 파괴가 게임/렌더 스레드에 계속 쌓였다.
*/

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "MetropiaProjectilePoolSubsystem.generated.h"

class AMetropiaProjectile;

/**
 * @brief 플레이어 투사체 풀. 클래스별로 쉬고 있는 투사체를 들고 있다가 다음 발사에 다시 쓴다.
 * @details
 *		쓰는 법은 SpawnActorDeferred / FinishSpawning과 같다.
 *			1. AcquireDeferred로 받는다(쉬는 것이 있으면 그것을, 없으면 새로 지연 생성).
 *			2. 데미지·치명타·이펙트 값을 넣는다.
 *			3. LaunchProjectile로 날린다(새 것은 FinishSpawning, 재사용은 다시 발사 준비).
 *		투사체는 명중하거나 수명이 끝나면 스스로 Release를 부른다. 풀이 가득 차 있으면 그때만 파괴한다.
 *		풀을 거치지 않고 만든 투사체(적 탄, 테스트)는 예전처럼 파괴된다.
 */
UCLASS()
class METROPIA_API UMetropiaProjectilePoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// 클래스마다 쉬게 둘 수 있는 최대 개수. 넘치면 파괴한다.
	static constexpr int32 MaxPooledPerClass = 48;

	AMetropiaProjectile* AcquireDeferred(TSubclassOf<AMetropiaProjectile> ProjectileClass, const FTransform& SpawnTransform,
		AActor* InOwner, APawn* InInstigator);

	void LaunchProjectile(AMetropiaProjectile* Projectile, const FTransform& SpawnTransform);

	// 투사체가 비행을 끝내고 부른다. 받아 주면 true, 풀이 가득 차 있으면 false(호출자가 파괴한다).
	bool Release(AMetropiaProjectile* Projectile);

	// 테스트용. 지금 쉬고 있는 투사체 수.
	int32 GetPooledCount(TSubclassOf<AMetropiaProjectile> ProjectileClass) const;

private:
	TMap<TObjectKey<UClass>, TArray<TWeakObjectPtr<AMetropiaProjectile>>> FreeProjectiles;
};
