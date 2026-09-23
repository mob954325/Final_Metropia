#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MetropiaAnimNotify_SpawnDecalActor.generated.h"

/**
 * @brief 몽타주 노티파이 시점에 바닥 데칼 액터를 스폰하는 시스템. ( KAN-743 )
 * @authors : 이창진
 *
 * @details Shooter_VFXPack의 BP_DecalExplosion / BP_DecalHit처럼 자체적으로 페이드/파괴를
 *          처리하는 데칼 블루프린트를 스폰만 해 주는 노티파이다. 데칼 자체의 소멸 타이머는
 *          그 블루프린트 안의 타임라인이 갖고 있으므로 여기서는 수명을 관리하지 않는다.
 *
 *          위치는 소켓 기준 오프셋으로 맞춘다. 에디터가 꺼져 있는 동안은 값을 알 수 없으니
 *          기본값만 넣어 뒀다. 이후 에디터에서 몽타주에 이 노티파이를 꽂고, 프리뷰를 보면서
 *          LocationOffset/RotationOffset/Scale을 눈으로 맞추면 된다(UMetropiaAnimNotify_PlaySocketEffect
 *          와 같은 조정 방식).
 *
 *          bProjectToGround을 쓰는 이유: 스킬 소켓은 보통 손이나 무기처럼 바닥보다 높은 자리에
 *          있다. 그 자리를 그대로 쓰면 데칼이 공중에 뜬다. 아래로 라인트레이스해 바닥 높이로
 *          스냅한다(AMetropiaBulletRainField::FindGroundLocation과 같은 방식).
 */
UCLASS()
class METROPIA_API UMetropiaAnimNotify_SpawnDecalActor : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

protected:
	// 스폰할 데칼 액터. Shooter_VFXPack/Blueprints/BP_DecalExplosion, BP_DecalHit 등.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	TSubclassOf<AActor> DecalActorClass;

	// 기준으로 삼을 소켓 이름. 없으면 메시 컴포넌트 자체의 위치를 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	FName SocketName = NAME_None;

	// 소켓 기준 위치 오프셋. 에디터에서 눈으로 맞춘다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	FVector LocationOffset = FVector::ZeroVector;

	// 소켓 회전에 곱해질 오프셋. 기본값이 -90도 피치인 이유는 데칼이 바닥을 보고 찍혀야 해서다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	FRotator RotationOffset = FRotator(-90.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	FVector Scale = FVector(1.f);

	// 스폰 위치 아래로 라인트레이스해 바닥에 붙인다. 손/무기 소켓처럼 공중에 뜬 소켓을 쓸 때 필요하다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	bool bProjectToGround = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal", meta=(EditCondition="bProjectToGround", ClampMin="0.0"))
	float GroundTraceDistance = 1000.f;

private:
	bool CanSpawnDecal(const UObject* WorldContextObject) const;

	FVector ResolveGroundLocation(const UObject* WorldContextObject, const FVector& InLocation) const;
};
