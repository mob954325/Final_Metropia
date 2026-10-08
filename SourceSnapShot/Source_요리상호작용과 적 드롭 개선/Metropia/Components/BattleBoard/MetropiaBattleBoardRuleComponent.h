#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayEffectTypes.h"
#include "Metropia/Actor/BattleBoard/MetropiaBattleBoardTypeDatas.h"
#include "MetropiaBattleBoardRuleComponent.generated.h"


class AMetropiaDungeonPlayerState;
class UAbilitySystemComponent;
class UGameplayEffect;
class UMetropiaBoardGraphComponent;

/**
 * @brief BattleBoardMapManager에 부착할 규칙 컴포넌트
 * @authors 이성호
 * @details 자기장 등 플랫폼 엑터에 적용할 내용이 포함되어 있는 클래스
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class METROPIA_API UMetropiaBoardRuleComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UMetropiaBoardRuleComponent();

protected:
	virtual void BeginPlay() override;

public:	
	// 델리게이트 등록을 위한 래퍼함수
	UFUNCTION()
	void PlatformDamageEventWrapper(int32 _);
	
	UFUNCTION(BlueprintCallable)
	void SetMagneticDamageToAllPlayer();

	UFUNCTION(BlueprintCallable)
	void RemoveMagneticDamageToAllPlayer();

	// 플랫폼 상태를 설정하는 함수
	UFUNCTION(BlueprintCallable)
	void SetPlatformState(
		UMetropiaBoardGraphComponent* GraphComponent,
		EStationLineType LineType,
		FName AreaName,
		EPlatformStateType State,
		bool bEnabled);

	// 탈출 노드 활성화 함수
	UFUNCTION(BlueprintCallable)
	void ActiveEscapeNodes(
		UMetropiaBoardGraphComponent* GraphComponent,
		int32 Num);
	
	// 매 초마다 데미지 입는 effect
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UGameplayEffect> MagneticDamageEffectClass;

private:
	
	// 플레이어가 서있는 플랫폼 상태 확인
	bool IsPlayerPlatformHasState(AMetropiaDungeonPlayerState* ps, EPlatformStateType platformState);
	
	TMap<TWeakObjectPtr<UAbilitySystemComponent>, FActiveGameplayEffectHandle> MagneticDamageEffectHandles;
};
