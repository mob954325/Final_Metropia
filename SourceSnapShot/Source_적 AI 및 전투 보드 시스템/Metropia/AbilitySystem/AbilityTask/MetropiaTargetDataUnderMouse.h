/**
 * @class 마우스 커서 아래의 위치 정보를 TargetData로 만들어 전달하는 AbilityTask 클래스.
 * @details
 * 		- 로컬 플레이어는 마우스 커서 아래 HitResult를 직접 계산한다.
 * 		- 계산한 HitResult를 TargetData로 만들어 서버에 전송한다.
 * 		- 서버는 클라이언트가 보낸 TargetData를 받아 처리한다.
 * 		- ValidData Delegate를 통해 외부 Ability로 TargetData를 전달한다.
 * 		- 주로 클릭 위치 기반 스킬, 투사체 발사, 타겟 지정 등에 사용한다.
 */

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "MetropiaTargetDataUnderMouse.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMetropiaMouseTargetDataSignature, const FGameplayAbilityTargetDataHandle&, DataHandle);

UCLASS()
class METROPIA_API UMetropiaTargetDataUnderMouse : public UAbilityTask
{
	GENERATED_BODY()

public:
	// 마우스 커서 TargetData AbilityTask를 생성한다.
	UFUNCTION(BlueprintCallable, Category="Ability|Tasks", meta=(DisplayName="MetropiaTargetDataUnderMouse", HidePin="OwningAbility", DefaultToSelf="OwningAbility", BlueprintInternalUseOnly="true"))
	static UMetropiaTargetDataUnderMouse* CreateTargetDataUnderMouse(UGameplayAbility* OwningAbility);

	// 유효한 TargetData가 준비되었을 때 호출된다.
	UPROPERTY(BlueprintAssignable)
	FMetropiaMouseTargetDataSignature ValidData;

private:
	virtual void Activate() override;

	void SendMouseCursorData();
	void OnTargetDataReplicatedCallback(const FGameplayAbilityTargetDataHandle& DataHandle, FGameplayTag ActivationTag);
};
