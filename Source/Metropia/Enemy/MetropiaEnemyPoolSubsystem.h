/**
 * @class : 스포너가 소환하는 적을 다시 쓰는 풀 UMetropiaEnemyPoolSubsystem
 */

/*
* [261022] 소환마다 적 액터를 만들고 지우던 것을 재사용으로 바꾼다.
*          적은 ASC·위젯·AI·인벤토리·메시를 가진 ACharacter라 생성과 BeginPlay 초기화가 비싸다.
*          설계: Content/Developers/user/EnemyPooling/Design.md
*/

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "MetropiaEnemyPoolSubsystem.generated.h"

class AMetropiaEnemyCharacterBase;

/**
 * @brief 적 풀. 클래스별로 쉬고 있는 적을 들고 있다가 다음 소환에 다시 쓴다.
 * @details
 *		쓰는 법은 SpawnActor / Destroy와 같다.
 *			1. Acquire로 받는다(쉬는 것이 있으면 되살려서, 없으면 새로 생성). 풀을 못 쓰는 클래스는 그냥 SpawnActor한다.
 *			2. 쓰다가 제거할 때는 ReleaseOrDestroy를 부른다. 풀 적은 쉬는 상태로 들어가고, 아니면 Destroy된다.
 *		사망 후 5초 뒤 제거(LifeSpanExpired)도 풀 적은 이 경로를 탄다.
 *		서버에서만 쓴다. 클라이언트는 bPooledIdle 복제로 따라온다.
 *		콘솔: Metropia.EnemyPool.Enable (0이면 새 소환에 풀을 쓰지 않는다), Metropia.EnemyPool.MaxPerClass
 */
UCLASS()
class METROPIA_API UMetropiaEnemyPoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	// 지정한 자리에 적을 놓아 돌려준다. 자리가 막혀 있으면 nullptr (SpawnActor의 AdjustIfPossibleButDontSpawnIfColliding와 같다).
	AMetropiaEnemyCharacterBase* Acquire(TSubclassOf<AMetropiaEnemyCharacterBase> EnemyClass, const FVector& Location, const FRotator& Rotation);

	// 적을 쉬는 상태로 만들어 보관한다. 받아 주면 true, 풀이 가득 차 있거나 풀 적이 아니면 false(호출자가 파괴한다).
	bool Release(AMetropiaEnemyCharacterBase* Enemy);

	// 풀 적이면 Release, 아니거나 풀이 가득 차 있으면 Destroy. 스포너와 적 코드가 Destroy 대신 쓴다.
	static void ReleaseOrDestroy(AMetropiaEnemyCharacterBase* Enemy);

	// 테스트용. 지금 쉬고 있는 적 수.
	int32 GetPooledCount(TSubclassOf<AMetropiaEnemyCharacterBase> EnemyClass) const;

	// 풀 사용 여부(콘솔 변수).
	static bool IsPoolingEnabled();

private:
	TMap<TObjectKey<UClass>, TArray<TWeakObjectPtr<AMetropiaEnemyCharacterBase>>> FreeEnemies;
};
