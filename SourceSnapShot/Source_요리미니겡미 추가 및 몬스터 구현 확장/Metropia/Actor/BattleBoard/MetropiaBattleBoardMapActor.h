#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaBattleBoardMapActor.generated.h"

class AMetropiaBattleBoardMapManagerActor;
class AMetropiaBattleBoardPlatformActor;
class USplineMeshComponent;
class AMetropiaEnemyPieceActor;
class AMetropiaDungeonPlayerState;
class AMetropiaBattleBoardPlayerPieceActor;
class UCameraComponent;
class USpringArmComponent;
class UStaticMesh;
class AMetropiaBattleBoardMapNodeActor;

/**
 * @class 플레이어가 사용할 미니맵 엑터
 * @authors 이성호
 * @brief MetropiaSubwayMiniMapNodeActor, PlayerPieceActor 관리 클래스로 M누를 때 나오는 미니맵
 *		  -> 노드 미니맵 관리 액터 클래스임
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
	UFUNCTION()
	void GenerateMiniMap();
	
	UFUNCTION()
	void HiddenMap(bool isHidden);
	bool TryAddPlayerPiece(AMetropiaDungeonPlayerState* ps);
	
	UCameraComponent* GetCameraComponent();
	
	bool MovePlayerPieceToCurrentLocation(AMetropiaDungeonPlayerState* PlayerState);
	bool MovePlayerPieceToNode(AMetropiaDungeonPlayerState* PlayerState, AMetropiaBattleBoardMapNodeActor* NodeActor);
	bool MovePlayerPieceToAreaName(AMetropiaDungeonPlayerState* PlayerState, const FString& AreaName);
	AMetropiaBattleBoardMapNodeActor* FindNodeByPlatform(AMetropiaBattleBoardPlatformActor* PlatformActor) const;
	AMetropiaBattleBoardMapNodeActor* FindNodeByAreaName(const FString& AreaName) const;

protected:
	void SetPlayerPieceToCurrentPosition();
	void GenerateNodeActors(AMetropiaBattleBoardMapManagerActor* mapManager);
	void GenerateMeshSpline(AMetropiaBattleBoardMapManagerActor* mapManager);
	
	UPROPERTY(EditAnywhere, Category = "MiniMap")
	TSubclassOf<AMetropiaBattleBoardMapNodeActor> NodeActorClass; // 임시 엑터

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMap", meta = (AllowPrivateAccess = true))
	TSubclassOf<AMetropiaBattleBoardPlayerPieceActor> PlayerPieceActorClass;

	UPROPERTY()
	TMap<TObjectPtr<AMetropiaDungeonPlayerState>, TObjectPtr<AMetropiaBattleBoardPlayerPieceActor>> PlayerPieces; // 플레이어 피스 정보
	
	UPROPERTY(VisibleAnywhere, Category = "MiniMap")
	TArray<TObjectPtr<AMetropiaBattleBoardMapNodeActor>> NodeActors;
	
	UPROPERTY(visibleAnywhere, Category = "MiniMap")
	TArray<TObjectPtr<USplineMeshComponent>> SplineMeshComponents; // noteActor 사이에 지하철 노선도를 표현할 선

	UPROPERTY(EditAnywhere, Category = "MiniMap")
	TObjectPtr<UStaticMesh> SplineStaticMesh;
	
	UPROPERTY(EditAnywhere, Category = "MiniMap")
	float MiniMapScale = 0.1f;	 // 미니맵 크기

	UPROPERTY(EditAnywhere, Category = "MiniMap")
	float NodeActorScale = 0.1f; // 미니맵 노드 크기
	
	UPROPERTY(EditAnywhere, Category = "MiniMap")
	float SplineMeshScale = 0.05f; // 스플라인 메쉬 크기

	// 미니맵 노드의 로컬 Z 높이
	UPROPERTY(EditAnywhere, Category = "MiniMap")
	float NodeLocalZOffset = 140.f;

	// 미니맵 노드 스폰 시 추가로 더하는 월드 Z 오프셋
	UPROPERTY(EditAnywhere, Category = "MiniMap")
	float NodeSpawnWorldZOffset = 50.f;

	// 미니맵 중심 기준으로 카메라 스프링암을 Y축으로 이동시키는 오프셋
	UPROPERTY(EditAnywhere, Category = "MiniMap")
	float CameraArmYOffset = -150.f;

	UPROPERTY(visibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RootSceneComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Components")
	TObjectPtr<USpringArmComponent> springArmComponent; // note cameraComponent용 sprintarm
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Components")
	TObjectPtr<UCameraComponent> cameraComponent; // 해당 엑터를 보는 카메라 컴포넌트
};
