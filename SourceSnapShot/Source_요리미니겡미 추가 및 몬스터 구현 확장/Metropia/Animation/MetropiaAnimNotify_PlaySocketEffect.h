#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaAnimNotify_PlaySocketEffect.generated.h"

class UNiagaraSystem;
class USceneComponent;
struct FMetropiaNiagaraEntry;
struct FMetropiaSoundEntry;

/**
 * @brief MuzzleSocket에 나이아가라를 스폰하는 notify
 * @author 이성호
 */
UCLASS()
class METROPIA_API UMetropiaAnimNotify_PlaySocketEffect : public UAnimNotify
{
	GENERATED_BODY()
	
public:
	// 노티파이 호출 시 효과를 재생할 메시를 찾고 사운드/나이아가라를 실행한다.
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	
protected:
	// 몽타주 노티파이 디테일 패널에서 넣을 총구화염 Niagara
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SocketEffect")
	FName SoundName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SocketEffect")
	FGameplayTag NiagaraTag;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SocketEffect")
	FVector ScaleMuliplier = {1.f,1.f,1.f};
	
	// Skeletal Mesh에 만들어둔 소켓 이름
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SocketEffect")
	FName SocketName = TEXT("MuzzleSocket");

	// 정확히 소켓에 붙일 거면 보통 0,0,0
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SocketEffect")
	FVector LocationOffset = FVector::ZeroVector;

	// 방향이 틀어졌을 때만 조정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SocketEffect")
	FRotator RotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SocketEffect")
	FVector Scale = FVector(1.0f);

private:
	// 효과를 재생할 수 있는 월드인지 확인한다. Dedicated Server에서는 재생하지 않는다.
	bool CanPlayNotifyEffect(const UObject* WorldContextObject) const;

	// Subsystem을 사용할 수 없는 미리보기 월드에서 Sound Settings의 DataAsset으로 SFX 항목을 찾는다.
	bool FindSoundEntryFromSettings(FName InSoundName, FMetropiaSoundEntry& OutEntry) const;

	// Subsystem을 사용할 수 없는 미리보기 월드에서 Niagara Settings의 DataAsset으로 나이아가라 항목을 찾는다.
	bool FindNiagaraEntryFromSettings(const FGameplayTag& InNiagaraTag, FMetropiaNiagaraEntry& OutEntry) const;

	// Sound Subsystem으로 SFX를 재생하고, Subsystem이 없으면 DataAsset 조회 경로로 재생한다.
	void PlayNotifySFX2D(const UObject* WorldContextObject, FName InSoundName) const;

	// Niagara Subsystem으로 효과를 스폰하고, Subsystem이 없으면 DataAsset 조회 경로로 스폰한다.
	void PlayNotifyNiagara(USceneComponent* AttachToComponent, const FGameplayTag& InNiagaraTag, FVector ScaleMultiplier) const;
};
