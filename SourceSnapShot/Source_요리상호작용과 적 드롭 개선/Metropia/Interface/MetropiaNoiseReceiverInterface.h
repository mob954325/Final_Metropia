#pragma once

#include "CoreMinimal.h"
#include "Metropia/MetropiaBattleDatas.h"
#include "UObject/Interface.h"
#include "MetropiaNoiseReceiverInterface.generated.h"

UINTERFACE(MinimalAPI)
class UMetropiaNoiseReceiverInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * @brief 소음 이벤트 호출용 인터페이스 
 * @authors 이성호
 * @details 플랫폼에 있는 모든 액터들은 해당 인터페이스의 함수 내용을 호출합니다. 
 */
class METROPIA_API IMetropiaNoiseReceiverInterface
{
	GENERATED_BODY()
public:
	/**
	 * @brief 소음 타입에 따른 행동을 수행합니다.
	 * @author 이성호
	 * @param noiseType 소음 타입
	 * @param emitLocation 소음이 방출된 위치
	 * @details 해당 함수에는 ENoiseType에 따른 행동을 정의합니다.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void OnNoiseDetected(ENoiseType noiseType, const FSubwayLocationData& emitLocation);
};
