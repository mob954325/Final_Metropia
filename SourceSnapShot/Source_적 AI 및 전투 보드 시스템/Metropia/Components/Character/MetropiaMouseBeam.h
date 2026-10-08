#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "MetropiaMouseBeam.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class USkeletalMeshComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaMouseBeam : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaMouseBeam();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	// Character가 가진 Weapon Skeletal Mesh를 넣어준다.
	void SetWeaponComponent(USkeletalMeshComponent* InWeaponComponent);

	// 권총/총 장착 시 true, 해제/근접무기 장착 시 false.
	UFUNCTION(BlueprintCallable, Category="Mouse Beam")
	void SetBeamEnabled(bool bInEnabled);

protected:
	virtual void BeginPlay() override;

private:
	void CreateBeamComponent();
	void UpdateBeam();
	void DeactivateBeam();
	bool CanUseBeam() const;

	// UMetropiaTargetDataUnderMouse와 같은 방식으로 마우스 목표 위치를 구한다.
	bool GetMouseTargetLocation(FVector& OutTargetLocation) const;

	bool IsOwnerLocallyControlled() const;

private:
	// BP에서 NS_Beam_Lazer를 넣는다.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	TObjectPtr<UNiagaraSystem> BeamSystem = nullptr;

	// 실제 발사 소켓과 반드시 같은 소켓 이름을 써야 한다.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	FName MuzzleSocketName = TEXT("MuzzleSocket");

	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	float BeamRange = 10000.0f;

	// RangedAttack과 조준 방향을 정확히 맞추려면 false여야 한다.
	// true로 바꾸면 탑다운용 수평 레이저가 되지만 실제 발사 방향과 달라질 수 있다.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	bool bUseMuzzleHeightForAim = false;

	// 로컬 플레이어만 마우스 커서가 있으므로 기본 true.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	bool bOnlyLocalPlayer = true;

	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam")
	bool bBeamEnabled = false;

	// UMetropiaTargetDataUnderMouse와 맞추기 위해 기본값은 Visibility.
	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam|Trace")
	TEnumAsByte<ECollisionChannel> MouseTraceChannel = ECC_Visibility;

	UPROPERTY(EditDefaultsOnly, Category="Mouse Beam|Debug")
	bool bDrawDebugBeam = false;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> WeaponComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> BeamComponent = nullptr;
};
