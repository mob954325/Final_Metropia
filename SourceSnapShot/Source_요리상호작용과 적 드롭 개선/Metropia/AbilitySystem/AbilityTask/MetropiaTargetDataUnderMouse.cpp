/*
 * [2600807] GetHitResultUnderCursor의 채널을 MouseAim으로 변경하였습니다.
 */

#include "MetropiaTargetDataUnderMouse.h"

#include "AbilitySystemComponent.h"
#include "GameFramework/PlayerController.h"

UMetropiaTargetDataUnderMouse* UMetropiaTargetDataUnderMouse::CreateTargetDataUnderMouse(UGameplayAbility* OwningAbility)
{
	return NewAbilityTask<UMetropiaTargetDataUnderMouse>(OwningAbility);
}

/**
 * @brief 마우스 커서 아래의 TargetData를 가져오는 AbilityTask를 활성화한다.
 * @details
 * 		- 로컬에서 조작 중이면 직접 마우스 커서 데이터를 보낸다.
 * 		- 로컬이 아니면 클라이언트가 보낸 TargetData를 기다린다.
 * 		- AbilitySpecHandle과 PredictionKey를 기준으로 TargetData Delegate를 등록한다.
 * 		- 이미 복제된 TargetData가 있으면 즉시 콜백을 호출한다.
 * 		- 아직 데이터가 없으면 RemotePlayerData를 기다리는 상태로 전환한다.
 */
void UMetropiaTargetDataUnderMouse::Activate()
{
	if (Ability->GetCurrentActorInfo()->IsLocallyControlled())
	{
		SendMouseCursorData();
		return;
	}

	const FGameplayAbilitySpecHandle SpecHandle = GetAbilitySpecHandle();
	const FPredictionKey ActivationPredictionKey = GetActivationPredictionKey();
	AbilitySystemComponent.Get()->AbilityTargetDataSetDelegate(SpecHandle, ActivationPredictionKey).AddUObject(this, &ThisClass::OnTargetDataReplicatedCallback);

	const bool bCalledDelegate = AbilitySystemComponent.Get()->CallReplicatedTargetDataDelegatesIfSet(SpecHandle, ActivationPredictionKey);
	if (!bCalledDelegate)
	{
		SetWaitingOnRemotePlayerData();
	}
}


/**
 * @brief 로컬 플레이어의 마우스 커서 HitResult를 TargetData로 만들어 서버에 보낸다.
 * @details
 * 		- PredictionWindow를 열어 예측 기반 처리를 지원한다.
 * 		- PlayerController가 없으면 중단한다.
 * 		- 마우스 커서 아래의 HitResult를 가져온다.
 * 		- HitResult를 FGameplayAbilityTargetData_SingleTargetHit에 담는다.
 * 		- TargetDataHandle을 서버에 복제한다.
 * 		- AbilityTask Delegate를 호출할 수 있으면 ValidData를 Broadcast한다.
 */
void UMetropiaTargetDataUnderMouse::SendMouseCursorData()
{
	FScopedPredictionWindow ScopedPrediction(AbilitySystemComponent.Get());

	APlayerController* PlayerController = Ability->GetCurrentActorInfo()->PlayerController.Get();
	if (!PlayerController)
	{
		return;
	}

	// 마우스 커서 아래의 충돌 정보를 가져온다.
	// TraceChannel을 MouseAim 채널으로 변경하였습니다. (260807 : 강성근)
	FHitResult CursorHit;
	PlayerController->GetHitResultUnderCursor(ECC_GameTraceChannel3, true, CursorHit);

	FGameplayAbilityTargetDataHandle DataHandle;
	FGameplayAbilityTargetData_SingleTargetHit* Data = new FGameplayAbilityTargetData_SingleTargetHit();
	Data->HitResult = CursorHit;
	DataHandle.Add(Data);

	// 생성한 TargetData를 서버로 보낸다.
	AbilitySystemComponent->ServerSetReplicatedTargetData(
		GetAbilitySpecHandle(),
		GetActivationPredictionKey(),
		DataHandle,
		FGameplayTag(),
		AbilitySystemComponent->ScopedPredictionKey);

	if (ShouldBroadcastAbilityTaskDelegates())
	{
		ValidData.Broadcast(DataHandle);
	}
}

/**
 * @brief 서버에서 클라이언트가 보낸 TargetData를 처리한다.
 * @details
 * 		- 복제된 TargetData를 소비해 중복 사용을 막는다.
 * 		- AbilityTask Delegate를 호출할 수 있으면 ValidData를 Broadcast한다.
*/
void UMetropiaTargetDataUnderMouse::OnTargetDataReplicatedCallback(const FGameplayAbilityTargetDataHandle& DataHandle, FGameplayTag ActivationTag)
{
	AbilitySystemComponent->ConsumeClientReplicatedTargetData(GetAbilitySpecHandle(), GetActivationPredictionKey());

	if (ShouldBroadcastAbilityTaskDelegates())
	{
		ValidData.Broadcast(DataHandle);
	}
}
