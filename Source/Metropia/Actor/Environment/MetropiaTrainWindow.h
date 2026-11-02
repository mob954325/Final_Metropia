/**
 * [261026] 열차 창문 파괴 연출용 액터 추가 (Procedural Mesh 방식)
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaTrainWindow.generated.h"

class UArrowComponent;
class UBoxComponent;
class UMaterialInterface;
class UProceduralMeshComponent;
class USceneComponent;

/**
 * @brief 열차 창문 한 장을 대신하는 파괴용 액터
 * @details
 *  - 열차 메시에 붙어 있는 유리 대신 깨지는 유리를 보여 준다. 보통 MetropiaTrainWindowBreakComponent가 관리한다.
 *  - 로컬 +X가 열차 바깥 방향, 유리 평면은 로컬 YZ, 원점은 창문 중심이다. 몬스터는 바깥에서 안쪽(-X)으로 부딪힌다.
 *  - BreakGlass 시 충돌 지점 중심 방사형 Voronoi로 유리를 쪼개고 조각마다 물리 시뮬레이션을 건다.
 *  - 파편은 PieceLifetime 뒤에 물리를 멈추고 FadeDuration 동안 작아지다가 사라진다. 한 번 깨면 복원하지 않는다.
 */
UCLASS(Blueprintable)
class METROPIA_API AMetropiaTrainWindow : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaTrainWindow();

	virtual void Tick(float DeltaSeconds) override;

	/**
	 * 유리를 깬다. 이미 깨졌다면 아무 일도 하지 않는다.
	 * @param WorldImpactPoint 충돌 지점 (월드)
	 * @param WorldImpactDir 충격 방향 (월드, 바깥 -> 안쪽)
	 * @param Strength 1.0 = 기본 세기
	 */
	UFUNCTION(BlueprintCallable, Category = "TrainWindow")
	void BreakGlass(const FVector& WorldImpactPoint, const FVector& WorldImpactDir, float Strength = 1.0f);

	/** 깨지기 전의 온전한 유리를 보이거나 숨긴다. (깨진 뒤에는 무시) */
	UFUNCTION(BlueprintCallable, Category = "TrainWindow")
	void SetIntactPaneVisible(bool bVisible);

	/** 남아 있는 파편을 수명과 상관없이 즉시 지운다. (열차 이동 시작 등) */
	UFUNCTION(BlueprintCallable, Category = "TrainWindow")
	void ClearPiecesImmediately();

	UFUNCTION(BlueprintPure, Category = "TrainWindow")
	bool IsBroken() const { return bBroken; }

	/** 몬스터가 창문 바깥에서 도약을 시작하는 위치 (캡슐 중심, 월드) */
	FVector GetEntryStartWorld() const;

	/** 몬스터가 안쪽에 착지할 위치의 수평 기준 (월드). 높이는 바닥 트레이스로 정한다. */
	FVector GetEntryLandingWorld() const;

	/** 아직 사라지지 않은 파편 수 */
	UFUNCTION(BlueprintPure, Category = "TrainWindow")
	int32 GetLivePieceCount() const { return LivePieceCount; }

	/** 창문 크기 (cm). 열차의 실제 창 크기에 맞춘다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow")
	FVector2D WindowSize = FVector2D(120.0, 90.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow", meta = (ClampMin = "0.1"))
	float GlassThickness = 2.0f;

	/** 깨질 때 만들 파편 수. 8개 창을 한꺼번에 깰 때는 30 이하를 권장한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow", meta = (ClampMin = "3"))
	int32 TargetPieceCount = 30;

	/** 열차 메시의 창 유리와 같은 머티리얼 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow")
	TSoftObjectPtr<UMaterialInterface> GlassMaterial;

	/** true면 온전한 유리를 숨긴 채로 시작한다. (열차 메시에 이미 유리가 있으므로 기본 true) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow")
	bool bStartWithPaneHidden = true;

	/** 온전한 유리가 보이는 동안 플레이어 등을 막는 충돌을 둘지. 열차 메시에 충돌이 있으면 끈다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow")
	bool bPaneBlocksCollision = false;

	/**
	 * true면 아래 UV 타일을 쓴다. false면 판 전체를 UV 0~1로 쓴다.
	 * 열차 유리는 아틀라스 텍스처의 판마다 다른 작은 타일을 쓰므로, 같은 모양을 내려면 켜고 값을 입력한다.
	 * 값은 Scripts/DumpTrainGlassTiles.py가 출력한다 (use=Y 판).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|GlassLook")
	bool bOverrideGlassUV = false;

	/** 이 판이 쓰는 아틀라스 타일의 최소 모서리 (U0, V0). 스크립트의 uv_u0, uv_v0 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|GlassLook", meta = (EditCondition = "bOverrideGlassUV"))
	FVector2D GlassUVMin = FVector2D::ZeroVector;

	/** 판 위에서 localY가 커질 때 U가 줄어드는 판이면 켠다 (스크립트의 flip_u) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|GlassLook", meta = (EditCondition = "bOverrideGlassUV"))
	bool bFlipGlassU = false;

	/** 판 위에서 localZ가 커질 때 V가 늘어나는 판이면 켠다 (스크립트의 flip_v) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|GlassLook", meta = (EditCondition = "bOverrideGlassUV"))
	bool bFlipGlassV = false;

	/** UV 1단위가 몇 cm인지. 타일 크기 = WindowSize / 이 값. 측면 창, 문, 전면 유리는 약 1310 (스크립트의 cm_per_uv) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|GlassLook", meta = (EditCondition = "bOverrideGlassUV", ClampMin = "1.0"))
	float GlassUVCmPerUnit = 1310.0f;

	/**
	 * 삼각형을 법선과 반대 방향으로 감는다. 열차 유리 메시는 모든 삼각형이 법선과 반대로 감겨 있어서
	 * 바깥에서 보면 뒷면으로 처리되고, 양면 머티리얼이 법선을 안쪽으로 뒤집는다 (반사와 조명이 달라진다).
	 * 열차 유리와 같은 모양을 내려면 켠다. 끄면 판 아래쪽이 하얗게 번져 보일 수 있다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|GlassLook")
	bool bReverseWinding = true;

	/** 판과 파편 메시에 탄젠트를 넣는다. 노멀 맵을 쓰는 열차 유리 머티리얼에서는 켠다 (원본과 같은 탄젠트). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|GlassLook")
	bool bGlassTangents = true;

	/** 파편이 사라지기 시작하기까지의 시간 (초). 0 이하면 사라지지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Pieces", meta = (ClampMin = "0.0", Units = "s"))
	float PieceLifetime = 6.0f;

	/** 수명이 끝난 파편이 작아져서 사라지는 데 걸리는 시간 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Pieces", meta = (ClampMin = "0.0", Units = "s"))
	float FadeDuration = 1.5f;

	/** 파편이 무시할 충돌 채널. 총알, 조준, 몬스터 같은 게임플레이 채널이 들어 있다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Pieces")
	TArray<TEnumAsByte<ECollisionChannel>> PieceIgnoredChannels;

	/** 깨질 때 테두리에 닿은 조각 중 떨어지지 않고 프레임에 남을 확률 (0이면 모두 떨어진다) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Remnants", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EdgeRemnantChance = 0.35f;

	/** 이 비율(창문 전체 면적 대비)보다 큰 조각은 남기지 않는다. 커다란 판이 매달려 있는 것을 막는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Remnants", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RemnantMaxAreaRatio = 0.08f;

	/** 충돌 지점에서 이 거리(cm) 안의 조각은 남기지 않는다. 몬스터가 지나가는 구멍 중앙을 비운다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Remnants", meta = (ClampMin = "0.0"))
	float RemnantImpactClearRadius = 30.0f;

	/** 남은 조각을 무작위로 기울이는 최대 각도 (도). 깨져서 매달린 느낌을 준다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TrainWindow|Remnants", meta = (ClampMin = "0.0", ClampMax = "20.0"))
	float RemnantTiltDegrees = 5.0f;

protected:
	virtual void BeginPlay() override;

private:
	enum class EPieceState : uint8 { Inactive, Simulating, Fading, Remnant };

	UProceduralMeshComponent* AcquirePiece(int32 PoolIndex);
	void DeactivatePiece(int32 PoolIndex);
	void ApplyPaneVisibility();

	UPROPERTY(VisibleAnywhere, Category = "TrainWindow")
	TObjectPtr<USceneComponent> Root;

	/**
	 * 몬스터 진입 연출의 시작점 (창문 바깥, 주황 화살표). 위치만 쓰이고 화살표 방향은 진행 방향을 보여 주는 표시이다.
	 * 뷰포트에서 보면서 옮길 수 있도록 BP_TrainWindow(이 클래스의 블루프린트)에서 조정한다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainWindow|Entry", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UArrowComponent> EntryStartPoint;

	/** 몬스터 진입 연출의 착지 기준점 (창문 안쪽, 초록 화살표). 수평 위치만 쓰이고 높이는 바닥 트레이스로 정한다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TrainWindow|Entry", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UArrowComponent> EntryLandingPoint;

	UPROPERTY(VisibleAnywhere, Category = "TrainWindow")
	TObjectPtr<UProceduralMeshComponent> Pane;

	UPROPERTY(VisibleAnywhere, Category = "TrainWindow")
	TObjectPtr<UBoxComponent> PaneCollision;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> PiecePool;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedGlassMaterial;

	// PiecePool과 같은 인덱스
	TArray<EPieceState> PieceStates;
	TArray<double> PieceStateStartTime;

	int32 LivePieceCount = 0;
	int32 RemnantCount = 0;
	bool bBroken = false;
	bool bPaneVisible = true;
};
