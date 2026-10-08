#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaBattleBoardMapNodeActor.generated.h"

class AMetropiaBattleBoardPlatformActor;

/**
 * @class 미니맵에서 사용하는 노드 엑터 클래스
 * @authors 이성호
 * @brief 해당 클래스와 직접적으로 연관된 맵 엑터가 저장되어있음.
 */
UCLASS()
class METROPIA_API AMetropiaBattleBoardMapNodeActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaBattleBoardMapNodeActor();

protected:
	virtual void BeginPlay() override;

public:	
	virtual void Tick(float DeltaTime) override;
	
	void SetPlatformActor(AMetropiaBattleBoardPlatformActor* actor);
	AMetropiaBattleBoardPlatformActor* GetPlatformActor();
	
private:
	// 해당 노드와 관련된 맵 엑터
	UPROPERTY(visibleAnywhere, BlueprintReadOnly, Category = "MiniMap", meta = (AllowPrivateAccess = true))
	TObjectPtr<AMetropiaBattleBoardPlatformActor> platformActor;
};
