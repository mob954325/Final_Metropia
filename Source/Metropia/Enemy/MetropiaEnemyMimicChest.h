#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaEnemyMimicChest.generated.h"

class UWidgetComponent;
/**
 * @brief 미믹상자(MIMIC_CHEST) 몬스터가 사용하는 캐릭터 클래스
 * @details 위장 중에는 무적·무반응 상태로 대기하다가, F키 상호작용을 받으면 각성해
 *			무적을 해제하고 Blackboard bIsAwake를 true로 설정한다.
 *			Behavior Tree는 깨어날 때 실행한다.
 */
UCLASS()
class METROPIA_API AMetropiaEnemyMimicChest : public AMetropiaEnemyCharacterBase, public IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	AMetropiaEnemyMimicChest();

	// 위장을 해제하고 전투를 시작한다. 이미 각성했다면 아무 동작도 하지 않는다.
	UFUNCTION(BlueprintCallable)
	void Wake();
	
	bool IsWake();
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;

protected:
	virtual void BeginPlay() override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaInteractionIconComponent> InteractionIconComponent;
	
private:	
	void ActiveHealthBar();
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mimic", meta = (AllowPrivateAccess = true))
	TObjectPtr<UWidgetComponent> HealthBarWidgetComponent;
	
	// 각성 여부. 중복 각성을 막기 위한 플래그.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mimic", meta = (AllowPrivateAccess = true))
	bool bHasWoken = false;
};
