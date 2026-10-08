#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaStairTeleportBase.generated.h"

class FBoolProperty;
class FObjectPropertyBase;
class UAbilitySystemComponent;
class APawn;

/**
 * @brief 계단 순간이동 BP(BP_Teleport)의 부모. 시퀀스가 끝났을 때 플레이어가 트리거 안에 있으면 그 트리거를 다시 발동한다. ( KAN-904 )
 * @authors : 이창진
 *
 * @details BP_Teleport는 트리거 BeginOverlap → Is Teleporting 가드 → 페이드 아웃 → 순간이동 → 페이드 인 →
 *          Is Teleporting=false 순서로 돈다(약 1.4초). 이 도중에 반대편 트리거에 들어오면 가드에 막혀 버려지고,
 *          시퀀스가 끝난 뒤에는 이미 안에 있으니 BeginOverlap이 다시 오지 않는다. 그대로 걸어가면 페이드 없이
 *          실제 계단 메시로 내려가 버린다(계단 메시는 걸을 수 있는 충돌이 없어 떨어지거나 떠 보인다).
 *          시퀀스 중에도 구르기 같은 어빌리티는 막히지 않으므로 전투 중에 쉽게 생긴다.
 *
 *          그래프는 BP에 그대로 두고, 여기서는 Is Teleporting이 꺼지는 순간만 지켜보다가 놓친 진입을
 *          그 트리거의 BeginOverlap으로 다시 알려 준다. 그러면 BP의 원래 시퀀스가 그대로 다시 돈다.
 *
 *          시퀀스 도중 구르기로 트리거를 아예 지나쳐 버리면 위 방법으로도 잡을 수 없다. 그래서 시퀀스가
 *          켜지는 순간 진행 중인 어빌리티를 끊고 State.AbilityLocked를 붙여, 끝날 때까지 어떤 어빌리티도
 *          켜지지 않게 한다. BP가 거는 SetIgnoreMoveInput은 이동 입력만 막고 어빌리티 입력은 막지 못한다.
 */
UCLASS()
class METROPIA_API AMetropiaStairTeleportBase : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaStairTeleportBase();

	virtual void Tick(float DeltaSeconds) override;

	/**
	 * 트리거 안에 남은 플레이어를 다시 확인해야 하는지 정한다.
	 * 시퀀스가 방금 끝났을 때(켜져 있다가 꺼짐)만 확인한다. 다시 알려서 시작된 시퀀스가 끝날 때는 확인하지 않는다.
	 * 도착 지점이 반대편 트리거와 겹치게 배치돼도 위아래로 무한히 오가지 않게 하기 위해서다.
	 */
	static bool ShouldRecheckTriggers(bool bWasTeleporting, bool bIsTeleporting, bool bEndedSequenceWasRecheck);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// BP에 있는 "순간이동 중" bool 변수 이름. BP에서 변수 이름을 바꾸면 여기도 맞춰야 한다.
	UPROPERTY(EditDefaultsOnly, Category="StairTeleport")
	FName TeleportingFlagName = TEXT("Is Teleporting");

	// 다시 확인할 트리거 컴포넌트 이름. BP 컴포넌트 이름 그대로다.
	UPROPERTY(EditDefaultsOnly, Category="StairTeleport")
	TArray<FName> TriggerComponentNames = { TEXT("Trigger_A"), TEXT("Trigger_B") };

	// BP가 시퀀스 시작 때 순간이동할 캐릭터를 담아 두는 변수 이름. 어빌리티를 잠글 대상을 여기서 찾는다.
	UPROPERTY(EditDefaultsOnly, Category="StairTeleport")
	FName TeleportPlayerVariableName = TEXT("TeleportPlayer");

private:
	bool IsTeleportingFlagSet() const;

	// 트리거 안에 플레이어가 있으면 그 트리거의 BeginOverlap을 다시 보낸다. 시퀀스가 다시 시작됐으면 true.
	bool TryRefireOverlappedTrigger();

	APawn* FindTeleportingPawn() const;

	// 시퀀스 동안 진행 중인 어빌리티를 끊고 새 발동을 막는다. 끝나면 반드시 풀어야 한다.
	void LockPlayerAbilities();
	void UnlockPlayerAbilities();

	// BeginPlay에서 찾아 둔 BP 변수. BP가 다시 컴파일돼도 이 액터 인스턴스의 클래스는 바뀌지 않는다.
	FBoolProperty* TeleportingFlagProperty = nullptr;
	FObjectPropertyBase* TeleportPlayerProperty = nullptr;

	// 잠금을 건 ASC. 시퀀스 중에 캐릭터가 바뀌어도 붙인 곳에서 정확히 뗀다.
	TWeakObjectPtr<UAbilitySystemComponent> LockedAbilitySystem;

	bool bWasTeleporting = false;

	// 지금 돌고 있는 시퀀스가 여기서 다시 알려서 시작된 것인지.
	bool bCurrentSequenceIsRecheck = false;
};
