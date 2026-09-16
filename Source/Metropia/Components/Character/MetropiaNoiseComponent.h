#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Metropia/MetropiaBattleDatas.h"
#include "MetropiaNoiseComponent.generated.h"


class AMetropiaBattleBoardMapManagerActor;

/**
 * @brief 소음 시스템 컴포넌트
 * @author 이성호
 * @details EmitNoise 함수로 행동에 대한 소음 타입과 현재 위치를 통해 범위만큼 모든 플랫폼의 액터들한테 정의된 인터페이스 내용을 실행시킨다.
 *			각 Range 변수를 조절해 캐릭터 별로 소음 범위를 설정할 수 있다.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class METROPIA_API UMetropiaNoiseComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UMetropiaNoiseComponent();

	void EmitNoise(ENoiseType noiseType, const FSubwayLocationData& currentLocationData);
	
protected:
	virtual void BeginPlay() override;
	
private:
	int GetNoiseRange(ENoiseType type) const;
	
	UPROPERTY()
	AMetropiaBattleBoardMapManagerActor* cachedMapManagerActor = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Noise", meta = (AllowPrivateAccess))
	int MoveNoiseRange = 2;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Noise", meta = (AllowPrivateAccess))
	int CraftNoiseRange = 1;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Noise", meta = (AllowPrivateAccess))
	int UseFirearmNoiseRange = 3;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Noise", meta = (AllowPrivateAccess))
	int OpenVaultNoiseRange = 4;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Noise", meta = (AllowPrivateAccess))
	int CombatNoiseRange = 3;
};
