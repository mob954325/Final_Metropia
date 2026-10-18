#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "MetropiaAbilityInputComponent.generated.h"

/**
 * 스킬이 바닥 위치를 고르는 중일 때 마우스 입력을 어떻게 다룰지. ( KAN-720 )
 *
 * Swallow가 따로 있는 이유가 있다. 총은 눌림이 아니라 "눌린 채 유지"로도 발사된다
 * (연사 때문에 InputTagHeld도 활성화를 시도한다). 눌림만 막으면 바로 다음 프레임의
 * 유지 입력이 총을 쏜다. 확정/취소는 눌림에서 한 번만, 유지되는 동안은 삼킨다.
 */
enum class EMetropiaSkillTargetingAction : uint8
{
	PassThrough,	// 평소대로 흘려보낸다
	Confirm,		// 고른 자리를 확정한다
	Cancel,			// 타게팅을 물린다
	Swallow,		// 아무 일도 하지 않고 끊는다
};

class UInv_InventoryControllerComponent;
class UMetropiaAbilitySystemComponent;
class APlayerController;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaAbilityInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaAbilityInputComponent();

	void OpenInventoryWidget();
	void InteractItem();
	void CursorTrace();
	void InputTagPressed(FGameplayTag InputTag);
	void InputTagReleased(FGameplayTag InputTag);
	void InputTagHeld(FGameplayTag InputTag);

	bool HasMatchingGameplayTag(const FGameplayTag& GameplayTag) const;

	/**
	 * 결과창이 떠 있는 동안 이 입력을 어빌리티로 넘기지 않을지 정한다. ( 261016 : KAN-992 )
	 *
	 * 전투 결과창이 떠도 총과 수류탄이 그대로 나갔다. 결과창은 두 경로로 만들어진다 —
	 * 실패는 GameHUDStack->AddWidget, 성공은 BP_Exit의 CreateWidget이다. 후자는 CommonUI
	 * 컨테이너 밖이라 GetDesiredInputConfig가 적용되지 않는다. 그래서 위젯 쪽이 아니라
	 * 입력이 모이는 이 지점에서 막는다. 만들어진 경로와 무관하게 걸린다.
	 *
	 * 인벤토리 토글만 통과시킨다. 결과창에서 인벤토리를 열 수 있어야 전리품을 확인한다.
	 *
	 * @param bIsBattleResultOpen State.BattleResultOpen이 붙어 있는가
	 * @param InputTag 이번에 들어온 입력
	 * @param ToggleInventoryTag 인벤토리 토글 입력 태그
	 */
	static bool ShouldSwallowForBattleResult(
		bool bIsBattleResultOpen, const FGameplayTag& InputTag, const FGameplayTag& ToggleInventoryTag);

	/**
	 * 타게팅 중 마우스 입력의 뜻을 정한다. 입력 경로(눌림/유지) 양쪽이 같이 쓴다.
	 * @param bIsTargeting State.SkillTargeting이 붙어 있는가
	 * @param bIsPressed 이번 호출이 눌림인가(false면 눌린 채 유지)
	 */
	static EMetropiaSkillTargetingAction ResolveSkillTargetingAction(
		bool bIsTargeting, const FGameplayTag& InputTag, bool bIsPressed);
	
	UPROPERTY(EditDefaultsOnly, Category = "Inventory|Input", meta=(Categories="InputTag"))
	FGameplayTag PrimaryInteractInputTag;
	
	UPROPERTY(EditDefaultsOnly, Category = "Inventory|Input", meta=(Categories="InputTag"))
	FGameplayTag ToggleInventoryInputTag;

private:
	APlayerController* GetOwningPlayerController() const;
	UMetropiaAbilitySystemComponent* GetMetropiaAbilitySystemComponent() const;
	bool GetCursorWorldLocation(FVector& OutCursorWorldLocation) const;

	bool bAutoRunning = false;
	
	void TryOpenBattleBoard();
};
