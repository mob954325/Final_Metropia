#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "MetropiaRollFxComponent.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraComponent;
class UPoseableMeshComponent;
class USkeletalMeshComponent;
class USkinnedAsset;

/**
 * @brief 구르기(Roll) 연출을 모아 둔 컴포넌트. ( 260917 : KAN-712 )
 * @details 화면 전체 포스트 프로세스가 아니라 캐릭터 위치 기준의 월드 스페이스 연출만 다룬다.
 *			스크린 스페이스 스피드 라인은 쓰지 않는다.
 *
 *			세 가지를 낸다.
 *			  땅 차기 : 발 소켓 아래 지면에 먼지와 파편을 뿌린다. 발이 땅을 차는 프레임에 노티파이로 부른다.
 *			  바디 트레일 : 몸에 붙는 나이아가라 리본. 구르는 동안만 켠다.
 *			  잔상 : 캐릭터 실루엣을 그 자리에 몇 장 남기고 짧게 지운다.
 *
 *			잔상은 PoseableMeshComponent에 그 순간의 포즈를 복사해 만든다. 캐릭터에 붙이지 않고
 *			월드 트랜스폼만 찍어두기 때문에 캐릭터가 굴러가도 잔상은 제자리에 남는다.
 *
 *			나이아가라는 태그로 찾는다(UMetropiaNiagaraFunctionLibrary). 태그를 비워두면 그 연출만
 *			조용히 건너뛰므로, 에셋을 다 만들기 전에도 안전하게 동작한다.
 */
UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaRollFxComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaRollFxComponent();

	// 발이 땅을 차는 순간. 발 소켓 아래로 트레이스해서 실제 바닥에 먼지와 파편을 뿌린다.
	UFUNCTION(BlueprintCallable, Category = "Metropia|RollFx")
	void PlayGroundKick(FName FootSocketName);

	// 착지 순간. 기존 발자국 더스트를 그대로 쓴다.
	UFUNCTION(BlueprintCallable, Category = "Metropia|RollFx")
	void PlayLandingDust();

	// 바디 트레일과 잔상을 켠다. 이미 켜져 있으면 아무 일도 하지 않는다.
	UFUNCTION(BlueprintCallable, Category = "Metropia|RollFx")
	void StartRollTrail();

	// 트레일을 끈다. 이미 나간 리본은 수명이 다할 때까지 두고 새로 내보내기만 멈춘다.
	UFUNCTION(BlueprintCallable, Category = "Metropia|RollFx")
	void StopRollTrail();

	// 잔상 한 장을 지금 자리에 남긴다.
	UFUNCTION(BlueprintCallable, Category = "Metropia|RollFx")
	void SpawnAfterimage();

	// 남은 시간과 수명으로 잔상의 불투명도를 구하는 순수 함수. 월드 없이 테스트하려고 분리했다.
	static float ComputeAfterimageOpacity(float Elapsed, float Lifetime, float StartOpacity);

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ── 켜고 끄기 ──────────────────────────────────────────────────────
	// 몽타주에서 노티파이를 지우지 않고도 연출을 하나씩 끌 수 있게 한다.
	// 노티파이를 지우면 되돌릴 때 시각을 다시 잡아야 하고, 몽타주는 SVN 애셋이라
	// 껐다 켜는 것만으로 커밋이 생긴다. 체크박스는 캐릭터 BP 한 곳만 건드린다.

	// 전체 스위치. 끄면 아래 개별 설정과 무관하게 구르기 연출이 전부 나오지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx")
	bool bEnableRollFx = true;

	// 구르기 시작에 발로 땅을 차는 먼지/파편
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx", meta = (EditCondition = "bEnableRollFx"))
	bool bEnableGroundKick = true;

	// 몸을 따라오는 나이아가라 트레일
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx", meta = (EditCondition = "bEnableRollFx"))
	bool bEnableBodyTrail = true;

	// 실루엣 잔상
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx", meta = (EditCondition = "bEnableRollFx"))
	bool bEnableAfterimage = true;

	// 착지 발밑 더스트(기존 발자국 더스트 재사용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx", meta = (EditCondition = "bEnableRollFx"))
	bool bEnableLandingDust = true;

	// ── 나이아가라 태그 ────────────────────────────────────────────────
	// 비워두면 그 연출만 건너뛴다.

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Niagara", meta = (Categories = "Niagara"))
	FGameplayTag GroundKickDustTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Niagara", meta = (Categories = "Niagara"))
	FGameplayTag GroundKickDebrisTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Niagara", meta = (Categories = "Niagara"))
	FGameplayTag BodyTrailTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Niagara", meta = (Categories = "Niagara"))
	FGameplayTag LandingDustTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Niagara")
	FVector GroundKickScale = FVector(1.6f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Niagara")
	FVector BodyTrailScale = FVector(1.f);

	// 바디 트레일을 붙일 소켓/본. 몸 뒤쪽에 선이 남도록 몸통 본을 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Niagara")
	FName BodyTrailSocketName = TEXT("spine_02");

	// 발 소켓 아래로 쏘는 트레이스 길이(cm). 계단·경사에서 먼지가 공중에 뜨는 것을 막는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Niagara", meta = (ClampMin = "0.0"))
	float GroundTraceDistance = 120.f;

	// ── 잔상 ───────────────────────────────────────────────────────────

	// 잔상에 입힐 반투명 실루엣 머티리얼. 비워두면 잔상을 만들지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Afterimage")
	TObjectPtr<UMaterialInterface> AfterimageMaterial;

	// 동시에 남길 수 있는 장수. 기획이 "1~2장, 짧고 가볍게"라 2로 둔다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Afterimage", meta = (ClampMin = "0", ClampMax = "8"))
	int32 MaxAfterimages = 2;

	// 잔상을 남기는 간격(초).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Afterimage", meta = (ClampMin = "0.01"))
	float AfterimageInterval = 0.09f;

	// 한 장이 사라지기까지의 시간(초).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Afterimage", meta = (ClampMin = "0.01"))
	float AfterimageLifetime = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Afterimage", meta = (ClampMin = "0", ClampMax = "1"))
	float AfterimageStartOpacity = 0.45f;

	// 머티리얼에서 불투명도를 받는 스칼라 파라미터 이름.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metropia|RollFx|Afterimage")
	FName AfterimageOpacityParamName = TEXT("Opacity");

private:
	// 잔상 한 장. 다 쓰면 지우지 않고 숨겨 두었다가 다음 잔상에 다시 쓴다. ( 261020 )
	struct FAfterimage
	{
		TWeakObjectPtr<UPoseableMeshComponent> Mesh;
		TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Materials;
		// 만들 때 쓴 메시. 캐릭터 메시가 바뀌면 이 잔상은 버리고 새로 만든다.
		TWeakObjectPtr<USkinnedAsset> Asset;
		float Elapsed = 0.f;
	};

	// 숨겨 둔 잔상을 꺼내거나(메시가 같을 때) 새로 만든다.
	bool AcquireAfterimage(AActor* Owner, USkeletalMeshComponent* Mesh, FAfterimage& OutAfterimage);
	// 잔상을 숨기고 쉬는 목록에 넣는다.
	void ReleaseAfterimage(FAfterimage&& Afterimage);

	USkeletalMeshComponent* GetOwnerMesh() const;

	// 발 소켓에서 아래로 트레이스해 실제 바닥 위치를 구한다. 실패하면 소켓 위치를 그대로 쓴다.
	FVector ComputeGroundLocation(const USkeletalMeshComponent* Mesh, FName SocketName) const;

	void UpdateAfterimages(float DeltaTime);
	void ClearAfterimages();

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> TrailComponent;

	bool bTrailActive = false;
	float TimeUntilNextAfterimage = 0.f;

	TArray<FAfterimage> Afterimages;
	TArray<FAfterimage> FreeAfterimages;
};
