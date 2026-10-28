#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "MetropiaEnemyCeilingSpider.generated.h"

class AMetropiaCharacter;
class AMetropiaSpiderWebTriggerActor;
class UPrimitiveComponent;
class UCableComponent;
class UMetropiaSpiderDescentComponent;

/**
 * @brief 적 거미가 사용하는 스크립트
 * @author 이성호
 * @author AMetropiaSpiderWebTriggerActor에 의해 BT가 활성화되며 Attack과 Chasing, Hit 상태만 존재한다.
 */
UCLASS()
class METROPIA_API AMetropiaEnemyCeilingSpider : public AMetropiaEnemyCharacterBase
{
	GENERATED_BODY()

public:
	AMetropiaEnemyCeilingSpider();

	UFUNCTION(BlueprintCallable, Category="Spider")
	void ActivateSpider(AMetropiaCharacter* Player);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spider|Ceiling")
	TObjectPtr<UMetropiaSpiderDescentComponent> SpiderDescentComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spider|Ceiling")
	TObjectPtr<UCableComponent> WebCable;

protected:
	virtual void BeginPlay() override;

	// 천장 매달림/하강 컴포넌트 상태가 복잡해 풀에서 제외한다. ( 261022 )
	virtual bool CanBePooled() const override { return false; }
	virtual void OnHit_Implementation(AActor* SourceActor, AActor* TargetActor) override;
	virtual void Die_Implementation(AActor* SourceActor) override;

private:
	UFUNCTION()
	void OnSpiderWebTriggered(AMetropiaCharacter* Player);
	void CompleteSpiderActivation();

	AMetropiaCharacter* ResolvePlayerAttacker(AActor* SourceActor) const;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Spider|Trigger", meta=(AllowPrivateAccess="true"))
	TObjectPtr<AMetropiaSpiderWebTriggerActor> SpiderWebTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spider|Activation", meta=(ClampMin="0.0", AllowPrivateAccess="true"))
	float ActivationDelay = 1.f;

	TWeakObjectPtr<AMetropiaCharacter> PendingActivationPlayer;
	bool bIsActivationPending = false;
	bool bIsActivated = false;
};