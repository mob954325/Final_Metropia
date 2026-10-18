/*
* [261002] 결과 위젯이 스스로 성공/실패를 판별하도록 IsSuccessResultWidget 추가
* @date 2026-10-02
* [260929] CombatSystemController 클래스명을 CombatDeathEffectController로 변경
* @date 2026-09-29
* [260929] 사망 시 MPC_Grayscale.Intensity를 1까지 보간하고 리셋 시 복원
* [260929] 사망 터널비전: MPC_Vision.Radius 목표값과 보간 추가, 두 반경 모두 현재보다 넓히지 않음
* [260929] 사망 터널비전: MPC_Vision.InnerRadius 목표값과 보간 추가
* [260929] 사망 연출 중 카메라 방향을 캐릭터로 보간하는 DeathCameraModifier 연결
* [260929] 결과 위젯을 성공/실패 클래스로 분리하고 BP에서 호출 가능한 ShowBattleResult 공개
* [260929] 결과 위젯 클래스의 외부 기본값 지정 명시
* @date 2026-09-29
* [260928] 플레이어 사망 시 전역 시간을 실제 시간 기준으로 0까지 감속하는 컴포넌트 추가
* [260928] 감속 완료 후 전투 결과 위젯을 GameHUDStack에 표시
* [260928] 사망 카메라 줌과 정지 후 결과창 대기 시간 추가
* @date 2026-09-28
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Containers/Ticker.h"
#include "CombatDeathEffectController.generated.h"

class UCommonActivatableWidget;
class ULevelSequence;
class UAnimInstance;
class UAnimMontage;
class APlayerCameraManager;
class UDeathCameraModifier;
class UMetropiaVisionVignetteComponent;
class UMetropiaDeathGrayscaleComponent;

UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UCombatDeathEffectController : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatDeathEffectController();

	// 서버에서 호출한다. 실제 시간 동안 전역 시간 배율을 부드럽게 0까지 내린다.
	UFUNCTION(BlueprintCallable, Category="Combat|Death")
	void StartDeathSlowdown();

	// 결과창 또는 리스폰에서 호출해 연출 전 시간 배율로 되돌린다.
	UFUNCTION(BlueprintCallable, Category="Combat|Death")
	void ResetDeathSlowdown();

	// 로컬 컨트롤러에서 결과 위젯을 GameHUDStack에 띄운다. 탈출(BP_Exit)은 성공, 사망은 실패.
	UFUNCTION(BlueprintCallable, Category="Combat|Result")
	void ShowBattleResult(bool bSuccess);

	// 결과 위젯이 탈출 성공용(BattleSuccessResultWidgetClass)인지 돌려준다. BP_Exit처럼 위젯을 직접 만들어도 위젯이 스스로 종류를 알 수 있게 한다.
	UFUNCTION(BlueprintPure, Category="Combat|Result")
	bool IsSuccessResultWidget(const UCommonActivatableWidget* ResultWidget) const;

	// 사망 연출 시퀀스에 사망 애니메이션이 들어 있는지. 있으면 플레이어 메시 래그돌 대신 그 모션으로 쓰러진다. ( KAN-978 )
	bool HasDeathAnimation() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerResetDeathSlowdown();

	UFUNCTION(Client, Reliable)
	void ClientBeginDeathPresentation(float InSlowdownDuration, float InResultDelayAfterStop,
		float InTargetFOV, float InTargetInnerRadius, float InTargetRadius);

	UFUNCTION(Client, Reliable)
	void ClientResetDeathPresentation();

	void BeginDeathPresentation(float InSlowdownDuration, float InResultDelayAfterStop,
		float InTargetFOV, float InTargetInnerRadius, float InTargetRadius);
	bool TickDeathPresentation(float DeltaTime);
	void StopDeathPresentation();

	// 시퀀스 곡선이 있으면 그 진행도, 없으면 예전 smoothstep(Alpha). ( KAN-978 )
	float GetPresentationProgress(FName CurveName, double ElapsedSeconds, float LegacyAlpha) const;
	void PlayDeathAnimation(APawn* Pawn);

	/**
	 * 사망 연출 시퀀스(LS_PlayerDeath). 여기에 사망 애니메이션과 연출 곡선(줌/캐릭터 바라보기/시야 좁힘/흑백/세상 멈춤)을 넣는다. ( KAN-978 )
	 * 곡선은 진행도(0=죽은 순간, 1=아래 목표값)이고 시퀀스 끝에 실패 결과창이 뜬다. 시퀀스는 재생하지 않고 실제 시간으로 읽는다.
	 * 비워 두면 예전 코드 연출(1초 감속 + 0.5초 뒤 결과창, 래그돌)을 그대로 쓴다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Death", meta=(AllowPrivateAccess="true", DisplayName="사망 연출 시퀀스"))
	TObjectPtr<ULevelSequence> DeathPresentationSequence = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Death", meta=(AllowPrivateAccess="true", ClampMin="0.01", UIMin="0.01"))
	float DeathSlowdownDuration = 1.0f;

	// 사망 순간에 좁혀질 카메라 시야각. 현재 FOV가 더 좁으면 넓히지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Death", meta=(AllowPrivateAccess="true", ClampMin="5.0", ClampMax="170.0"))
	float DeathZoomTargetFOV = 45.f;

	// 사망 순간 MPC_Vision.InnerRadius가 보간될 목표값(터널비전). 줌과 같은 시간·곡선을 쓴다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Death", meta=(AllowPrivateAccess="true", ClampMin="0.0", UIMin="0.0"))
	float DeathTunnelVisionInnerRadius = 0.f;

	// 사망 순간 MPC_Vision.Radius(거리 비네트 반경)가 보간될 목표값. 현재 값보다 크면 넓히지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Death", meta=(AllowPrivateAccess="true", ClampMin="0.0", UIMin="0.0"))
	float DeathTunnelVisionRadius = 300.f;

	// 전역 시간이 0에 도달한 다음 결과창을 띄우기 전까지 기다리는 실제 초.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Death", meta=(AllowPrivateAccess="true", ClampMin="0.0", UIMin="0.0"))
	float ResultDelayAfterStop = 0.5f;

	// BP_Exit으로 탈출했을 때 띄울 결과 위젯 (WBP_BattleResultMain_Success).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Result", meta=(AllowPrivateAccess="true"))
	TSubclassOf<UCommonActivatableWidget> BattleSuccessResultWidgetClass = nullptr;

	// 사망 연출이 끝났을 때 띄울 결과 위젯 (WBP_BattleResultMain_Fail).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Result", meta=(AllowPrivateAccess="true"))
	TSubclassOf<UCommonActivatableWidget> BattleFailResultWidgetClass = nullptr;

	float StartRealTimeSeconds = 0.f;
	float InitialGlobalTimeDilation = 1.f;
	float SavedMinGlobalTimeDilation = 0.0001f;
	bool bDeathSlowdownActive = false;

	FTSTicker::FDelegateHandle PresentationTickerHandle;
	TWeakObjectPtr<APlayerCameraManager> DeathCameraManager;
	TWeakObjectPtr<UDeathCameraModifier> DeathCameraModifier;
	TWeakObjectPtr<UMetropiaVisionVignetteComponent> DeathVisionVignette;
	TWeakObjectPtr<UMetropiaDeathGrayscaleComponent> DeathGrayscale;
	double PresentationStartRealTimeSeconds = 0.0;
	double PresentationStopRealTimeSeconds = -1.0;
	float PresentationSlowdownDuration = 1.f;
	float PresentationResultDelayAfterStop = 0.5f;
	float PresentationInitialFOV = 90.f;
	float PresentationTargetFOV = 45.f;
	float PresentationInitialInnerRadius = 150.f;
	float PresentationTargetInnerRadius = 0.f;
	float PresentationInitialRadius = 900.f;
	float PresentationTargetRadius = 300.f;
	float PresentationInitialGrayscaleIntensity = 0.f;
	// 사망 모션. 세상 시간 정지와 상관없이 연출 티커가 실제 시간으로 위치를 정한다. ( KAN-978 )
	TWeakObjectPtr<UAnimInstance> DeathAnimInstance;
	TWeakObjectPtr<UAnimMontage> DeathMontage;
};
