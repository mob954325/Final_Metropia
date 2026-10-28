/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 컴포넌트 참조 카테고리를 Components로 정리
*/
// @date 2026-10-23
#pragma once

#include "CoreMinimal.h"
#include "MetropiaEnemyCharacterBase.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaEnemyMimicChest.generated.h"

class UQuestInteractionComponent;

class UWidgetComponent;
class UCameraShakeBase;
class UMaterialInterface;
class UDecalComponent;
class UGameplayEffect;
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
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UQuestInteractionComponent> QuestInteractionComponent;

	AMetropiaEnemyMimicChest();

	// 위장을 해제하고 전투를 시작한다. 이미 각성했다면 아무 동작도 하지 않는다.
	UFUNCTION(BlueprintCallable)
	void Wake();
	
	UFUNCTION(BlueprintCallable)
	void Sleep();
	
	bool IsWake();
	virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;

	// 카메라 쉐이크 (바닥 착지 시)
	TSubclassOf<UCameraShakeBase> GetLandingCameraShakeClass() const { return LandingCameraShakeClass; }
	float GetLandingCameraShakeInnerRadius() const { return LandingCameraShakeInnerRadius; }
	float GetLandingCameraShakeOuterRadius() const { return LandingCameraShakeOuterRadius; }
	float GetLandingCameraShakeFalloff() const { return LandingCameraShakeFalloff; }
	
	// 바닥 데칼 (바닥 착지 시)
	UMaterialInterface* GetLandingDecalMaterial() const { return LandingDecalMaterial.Get(); }
	FVector GetLandingDecalSize() const { return LandingDecalSize; }
	float GetLandingDecalFadeStartDelay() const { return LandingDecalFadeStartDelay; }
	float GetLandingDecalFadeDuration() const { return LandingDecalFadeDuration; }
	FName GetLandingSoundId() const { return LandingSoundId; }

	// 점프 예고 원과 착지 피해는 Jump 태스크가 시작/종료한다.
	void StartJumpWarning(const FVector& GroundLocation, float Duration);
	void StopJumpWarning();
	void ApplyJumpLandingDamage(const FVector& ImpactLocation);

protected:
	virtual void BeginPlay() override;

	// 위장/각성/상호작용 위젯 상태가 복잡해 풀에서 제외한다. ( 261022 )
	virtual bool CanBePooled() const override { return false; }
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UMetropiaInteractionIconComponent> InteractionIconComponent;
	
private:	
	void ActiveHealthBar();
	void UpdateJumpWarning();
	void ClearJumpWarning();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastStartJumpWarning(const FVector& GroundLocation, float Duration, float ServerStartTime);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastStopJumpWarning();
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mimic", meta = (AllowPrivateAccess = true))
	TObjectPtr<UWidgetComponent> HealthBarWidgetComponent;
	
	// 각성 여부. 중복 각성을 막기 위한 플래그.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mimic", meta = (AllowPrivateAccess = true))
	bool bHasWoken = false;

	// 착지 시 재생할 카메라 쉐이크 클래스
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Landing Effect", meta = (AllowPrivateAccess = true))
	TSubclassOf<UCameraShakeBase> LandingCameraShakeClass;

	// 최대 세기의 카메라 쉐이크가 적용되는 반경
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Landing Effect", meta = (AllowPrivateAccess = true, ClampMin = "0.0"))
	float LandingCameraShakeInnerRadius = 300.f;

	// 카메라 쉐이크가 적용되는 최대 반경
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Landing Effect", meta = (AllowPrivateAccess = true, ClampMin = "0.0"))
	float LandingCameraShakeOuterRadius = 1000.f;

	// 거리에 따른 카메라 쉐이크 세기 감쇠값
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Landing Effect", meta = (AllowPrivateAccess = true, ClampMin = "0.0"))
	float LandingCameraShakeFalloff = 1.f;

	// 착지 지점에 생성할 데칼 머티리얼
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Landing Effect", meta = (AllowPrivateAccess = true))
	TObjectPtr<UMaterialInterface> LandingDecalMaterial = nullptr;

	// 착지 데칼의 투영 크기
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Landing Effect", meta = (AllowPrivateAccess = true))
	FVector LandingDecalSize = FVector(64.f);

	// 착지 데칼이 사라지기 시작하기 전까지 유지되는 시간
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Landing Effect", meta = (AllowPrivateAccess = true, ClampMin = "0.0"))
	float LandingDecalFadeStartDelay = 5.f;

	// 착지 데칼의 페이드아웃 지속 시간
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Landing Effect", meta = (AllowPrivateAccess = true, ClampMin = "0.0"))
	float LandingDecalFadeDuration = 2.f;

	// 착지 시 재생할 프로젝트 SFX ID
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Landing Effect", meta = (AllowPrivateAccess = true))
	FName LandingSoundId = NAME_None;

	// 원의 최종 반경은 착지 피해 판정 반경과 같다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Jump Attack", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMaterialInterface> JumpWarningMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Jump Attack", meta=(AllowPrivateAccess="true", ClampMin="0.0"))
	float JumpWarningStartRadius = 24.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Jump Attack", meta=(AllowPrivateAccess="true", ClampMin="1.0"))
	float JumpDamageRadius = 250.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Jump Attack", meta=(AllowPrivateAccess="true", ClampMin="1.0"))
	float JumpWarningProjectionDepth = 512.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Jump Attack", meta=(AllowPrivateAccess="true", ClampMin="0.0"))
	float JumpDamageVerticalTolerance = 200.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Jump Attack", meta=(AllowPrivateAccess="true", ClampMin="0.0"))
	float JumpDamage = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mimic|Jump Attack", meta=(AllowPrivateAccess="true"))
	TSubclassOf<UGameplayEffect> JumpDamageEffectClass;

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> JumpWarningDecal = nullptr;

	FTimerHandle JumpWarningTimerHandle;
	float JumpWarningStartTime = 0.f;
	float JumpWarningDuration = 0.f;
};
