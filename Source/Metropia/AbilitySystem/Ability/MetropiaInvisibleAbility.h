#pragma once

#include "CoreMinimal.h"
#include "MetropiaGameplayAbility.h"
#include "MetropiaInvisibleAbility.generated.h"

/**
 * @brief 투명화 하는 어빌리티.
 * @author 이성호
 * @details Active시 메쉬만 투명해진다. 종료 시에는 다시 원래대로 돌아온다.
 *			에디터에서 투명태그가 있는 메쉬만 투명 처리된다.
 *			
 *			[260922]
 *			투명화 보간 처리 추가
 */
UCLASS()
class METROPIA_API UMetropiaInvisibleAbility : public UMetropiaGameplayAbility
{
	GENERATED_BODY()
public:
	UMetropiaInvisibleAbility();


	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle, 
		const FGameplayAbilityActorInfo* ActorInfo, 
		const FGameplayAbilityActivationInfo ActivationInfo, 
		const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle, 
		const FGameplayAbilityActorInfo* ActorInfo, 
		const FGameplayAbilityActivationInfo ActivationInfo, 
		bool bReplicateEndAbility, bool bWasCancelled) override;
	
	// 투명 복구 요청 함수
	void RequestRestoreInvisible();
protected:
	void ApplyInvisible(AActor* Actor);	
	void RestoreInvisible();
	
	void CreateShadowDecal(AActor* AvatarActor);
	void CollectMeshOnce(AActor* AvatarActor);
	
	UFUNCTION()
	void OnDurationFinished();
	
	void OnApplyInvisibleHandle();
	void OnRestoreInvisibleHandle();
	void CreateApplyInvisibleTimer();
	void CreateRestoreInvisibleTimer();
	
	UPROPERTY(EditDefaultsOnly, Category="Invisible|Shadow")
	TObjectPtr<UMaterialInterface> ShadowDecalMaterial;
	
	UPROPERTY(EditDefaultsOnly, Category="Invisible|Shadow")
	FVector ShadowDecalSize = FVector(40.f, 120.f , 120.f);	
	
	// 해당 태그가 붙은 메쉬를 찾아서 투명 처리한다.
	UPROPERTY(EditDefaultsOnly, Category="Invisible")
	FName InvisiableMeshTag = TEXT("Invisible");
	
	// 반투명/디더 머티리얼 (Opacity 파라미터 "Opacity" 를 가진 M_ 머티리얼)
	UPROPERTY(EditDefaultsOnly, Category="Invisible")
	TObjectPtr<UMaterialInterface> InvisibleMaterial = nullptr;
	
	UPROPERTY(EditDefaultsOnly, Category="Invisible", meta=(ClampMin="0.0", ClampMax="1.0"))
	float TargetOpacity = 0.15f;
	
	UPROPERTY(EditDefaultsOnly, Category="Invisible")
	bool bBlockDamageWhileInvisible = false;
	
	UPROPERTY(EditDefaultsOnly, Category="Invisible")
	bool bKeepMeshShadow = true;	
	
	UPROPERTY(EditDefaultsOnly, Category="Invisible")
	float InvisibleDuration = 3.f;

	UPROPERTY(EditDefaultsOnly, Category="Invisible")
	float FadeInTime = 1.f;
	
	UPROPERTY(EditDefaultsOnly, Category="Invisible")
	float FadeOutTime = 1.f;
	
	
private:
	// 되돌리기 위한 머터리얼 매쉬 캐싱
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMeshComponent>> AffectedMeshes;
	
	// 
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> AffectedMaterials;
	
	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> SpawnedShadowDecal = nullptr;
	
	UPROPERTY()
	FTimerHandle ApplyInvisibleTimerHandle; // 투명화 타이머.
	
	UPROPERTY()
	FTimerHandle RestoreInvisibleTimerHandle; // 투명화 해제 타이머.
	
	float CurrentOpacity = 1.f;
	
	// Fade 시작 시점의 Opacity
	float FadeStartOpacity = 1.0f;

	// Fade 시작 시간
	float FadeStartTime = 0.0f;
	
	// 중복 복원 요청 방지
	bool bIsRestoring = false;
};
