#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "MetropiaEnemyWildBoar.generated.h"

class UBoxComponent;
/**
 * @brief wildBoar가 사용하는 캐릭터 클래스
 * @author 이성호
 */
UCLASS()
class METROPIA_API AMetropiaEnemyWildBoar : public AMetropiaEnemyCharacterBase
{
	GENERATED_BODY()
public:
	AMetropiaEnemyWildBoar();
	
	virtual void BeginPlay() override;
	
	UFUNCTION()
	void StartRush();
	
	UFUNCTION()
	void StopRush();
	
	UFUNCTION()
	void OnRushBoxOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
							   const FHitResult& SweepResult);

protected:	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Enemy|WildBoar")
	TObjectPtr<UBoxComponent> RushBoxComponent; // 돌진할 때 사용하는 박스 컴포넌트
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|WildBoar")
	float RushSpeed = 1000.f; // 돌진 시 속도
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|WildBoar")
	float RushKnockBackPower = 3000.f; // 돌진 시 속도
};