#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaBattleBoardMapActor.generated.h"

class AMetropiaDungeonPlayerState;
class AMetropiaBattleBoardPlayerPieceActor;
class UCameraComponent;
class USpringArmComponent;
class AMetropiaBattleBoardMapNodeActor;

/**
 * @class 플레이어가 사용할 미니맵 엑터
 * @authors 이성호
 * @brief MetropiaSubwayMiniMapNodeActor, PlayerPieceActor 관리 클래스로 M누를 때 나오는 미니맵
 */
UCLASS()
class METROPIA_API AMetropiaBattleBoardMapActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaBattleBoardMapActor();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
public:	
	virtual void Tick(float DeltaTime) override;
	
	UFUNCTION()
	void GenerateMiniMap();
	
	UFUNCTION()
	void HiddenMap(bool isHidden);
	bool TryAddPlayerPiece(AMetropiaDungeonPlayerState* ps);

protected:
	UPROPERTY(EditAnywhere, Category = "MiniMap")
	TSubclassOf<AMetropiaBattleBoardMapNodeActor> NodeActorClass; // 임시 엑터

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMap", meta = (AllowPrivateAccess = true))
	TSubclassOf<AMetropiaBattleBoardPlayerPieceActor> PlayerPieceActorClass;
	
	UPROPERTY(VisibleAnywhere, Category = "MiniMap")
	TArray<TObjectPtr<AMetropiaBattleBoardMapNodeActor>> NodeActors;
	
	UPROPERTY(EditAnywhere, Category = "MiniMap")
	float MiniMapScale = 0.1f;	 // 미니맵 크기

	UPROPERTY(EditAnywhere, Category = "MiniMap")
	float NodeActorScale = 0.1f; // 미니맵 노드 크기
	
	UPROPERTY(visibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RootSceneComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Components")
	TObjectPtr<USpringArmComponent> springArmComponent; // note cameraComponent용 sprintarm
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Components")
	TObjectPtr<UCameraComponent> CameraComponent; // 해당 엑터를 보는 카메라 컴포넌트
};
