#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "MetropiaLensFlareComponent.generated.h"

class AActor;
class APlayerController;
class UMaterialParameterCollection;

// 컴포넌트와 트리거 박스가 같이 쓴다. 각자 DEFINE_LOG_CATEGORY_STATIC을 하면 유니티 빌드에서 충돌한다.
METROPIA_API DECLARE_LOG_CATEGORY_EXTERN(LogMetropiaLensFlare, Log, All);

/**
 * @brief 몬스터가 화면(NDC) 안에 처음 들어온 순간, 그 화면 위치에서 렌즈 플레어가 번지며
 *			플레이어 카메라를 잠깐 덮는 연출을 재생하는 컴포넌트. 플레이어 캐릭터에 붙인다.
 * @details UMetropiaHitVignetteComponent/UMetropiaHitBlurComponent와 같은 패턴이다.
 *			값 계산은 C++이 하고 화면은 포스트 프로세스 머티리얼(PP_LensFlare)이 그린다.
 *			MPC에 세기(스칼라)와 플레어가 시작될 화면 위치(벡터)를 써 넣는다.
 *
 *			시야 게이팅(UMetropiaVisibilityGatedComponent)과는 판정이 다르다. 그쪽은 거리/LOS/시야각이고
 *			여기는 "카메라에 실제로 잡혔는가"라서 화면 투영을 쓴다. 두 값은 서로 어긋날 수 있다.
 *
 *			화면 투영은 로컬 플레이어의 뷰포트가 있어야 하므로 데디케이티드 서버에서는 아무 일도 하지 않는다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaLensFlareComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaLensFlareComponent();

	// 에디터에서 만든 MPC_LensFlare 에셋을 여기에 할당한다. 비어 있으면 아무 일도 하지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare")
	TObjectPtr<UMaterialParameterCollection> LensFlareMPC;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare")
	FName IntensityParamName = "FlareIntensity";

	// 플레어가 뻗어 나오기 시작할 화면 위치(UV, 0~1). 벡터 파라미터의 X/Y만 쓴다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare")
	FName ScreenUVParamName = "FlareScreenUV";

	// 서서히 밝아지는 시간. 0이면 즉시 최대치가 된다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Timing", meta=(ClampMin="0"))
	float RampUpDuration = 0.45f;

	// 최대치를 유지하는 시간
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Timing", meta=(ClampMin="0"))
	float HoldDuration = 0.15f;

	// 사라지는 시간. 올라가는 시간보다 길어야 눈뽕이 여운으로 남는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Timing", meta=(ClampMin="0"))
	float FadeOutDuration = 0.8f;

	/**
	 * 화면 진입으로 인정할 NDC 여유. NDC는 화면 중앙 0, 좌우/상하 끝이 ±1이다.
	 * 0이면 화면에 1픽셀이라도 걸치는 순간 터진다. 값을 키우면 더 안쪽까지 들어와야 터진다.
	 * 음수를 주면 화면 밖에서도 인정되므로 막아 둔다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Detection", meta=(ClampMin="0", ClampMax="0.9"))
	float NdcMargin = 0.05f;

	/**
	 * 레벨 전체의 적을 스스로 훑어서 터뜨릴지. 기본은 꺼 둔다.
	 *
	 * 켜면 화면에 들어오는 적마다 전부 터져서, 적이 몰려 나오는 구간에서는 정신이 없다.
	 * 그래서 평소에는 AMetropiaLensFlareTriggerActor(트리거 박스)로 원하는 자리에서만 터뜨리고,
	 * 이 값은 전체 구간에 걸고 싶을 때만 켠다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Detection")
	bool bAutoDetectEnemies = false;

	// 화면 진입 검사 주기(초). 매 틱 볼 필요가 없어 기본은 10Hz다. bAutoDetectEnemies일 때만 쓴다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Detection", meta=(ClampMin="0.01"))
	float ScanInterval = 0.1f;

	// 적 목록을 다시 모으는 주기(초). 적 레지스트리가 없어 전체 검색을 쓰므로 자주 하면 안 된다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Detection", meta=(ClampMin="0.1"))
	float EnemyRefreshInterval = 2.0f;

	/**
	 * 화면에 들어와도 벽 뒤면 무시할지. 끄면 벽 너머 적에게도 터진다.
	 *
	 * 트레이스는 카메라가 아니라 캐릭터 눈높이에서 쏜다. 이 게임은 위에서 내려다보는 시점이라
	 * 카메라가 천장 위에 있어서, 카메라에서 쏘면 화면에 멀쩡히 보이는 적도 전부 천장에 막힌다.
	 * UMetropiaVisibilityGatedComponent도 같은 이유로 캐릭터 기준으로 쏜다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Detection")
	bool bRequireLineOfSight = true;

	// 트레이스 시작점을 캐릭터 발밑에서 얼마나 올릴지. VisibilityGated 컴포넌트와 같은 값으로 둔다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Detection", meta=(ClampMin="0"))
	float EyeHeightOffset = 80.f;

	// 트레이스 도착점을 적 발밑에서 얼마나 올릴지.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Detection", meta=(ClampMin="0"))
	float TargetHeightOffset = 60.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Detection")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	// 켜면 매 검사마다 몇 마리가 어떤 이유로 걸러졌는지 로그를 남긴다. 연출이 안 나올 때 원인을 찾는 용도다.
	// 0.1초마다 찍혀 시끄러우므로 기본은 꺼 둔다. 실제 발동 로그는 이 값과 무관하게 남는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="LensFlare|Detection")
	bool bLogDetection = false;

	// 화면 위치를 직접 주고 연출을 시작한다. 디버그나 다른 트리거에서 부를 수 있다.
	UFUNCTION(BlueprintCallable, Category="LensFlare")
	void TriggerFlareAt(FVector2D ScreenUV, float IntensityScale = 1.f);

	// 월드 위치를 화면으로 투영해서 연출을 시작한다. 트리거 박스가 쓰는 입구다.
	// 그 자리가 화면 밖이면 가장 가까운 화면 가장자리에서 시작한다(연출은 그대로 나간다).
	UFUNCTION(BlueprintCallable, Category="LensFlare")
	void TriggerFlareAtWorldLocation(FVector WorldLocation, float IntensityScale = 1.f);

	// 그 액터가 지금 화면에 잡히는지(NDC + 가림 판정). 잡히면 화면 UV를 돌려준다.
	UFUNCTION(BlueprintCallable, Category="LensFlare")
	bool IsActorOnScreen(const AActor* Target, FVector2D& OutScreenUV) const;

	// 이미 한 번 터뜨린 대상인지. 개체마다 최초 1회를 지키기 위한 것이다.
	UFUNCTION(BlueprintCallable, Category="LensFlare")
	bool HasSeenActor(const AActor* Target) const;

	UFUNCTION(BlueprintCallable, Category="LensFlare")
	void MarkActorSeen(AActor* Target);

	// 로컬 플레이어의 렌즈 플레어 컴포넌트를 찾는다. 트리거 박스가 자기 주인을 찾는 용도다.
	UFUNCTION(BlueprintCallable, Category="LensFlare", meta=(WorldContext="WorldContextObject"))
	static UMetropiaLensFlareComponent* FindLocalPlayerLensFlare(const UObject* WorldContextObject);

	// "이미 본 적" 기록을 비운다. 던전을 다시 시작할 때 부르면 처음부터 다시 터진다.
	UFUNCTION(BlueprintCallable, Category="LensFlare")
	void ResetSeenActors();

	/**
	 * 경과 시간으로 세기(0~1)를 구하는 순수 함수. 월드 없이 테스트하려고 분리했다.
	 * 램프업 구간은 부드럽게 들어가도록 제곱을 쓴다(선형이면 시작이 툭 튄다).
	 */
	static float ComputeFlareIntensity(float Elapsed, float RampUp, float Hold, float FadeOut);

	// NDC 좌표가 화면 안인지. Margin만큼 안쪽으로 좁혀서 본다.
	static bool IsInsideNdc(const FVector2D& Ndc, float Margin);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	// 아직 본 적 없는 적 중에 화면에 들어온 것이 있으면 연출을 시작한다.
	void ScanForNewlyVisibleEnemies();

	// 적 목록을 다시 모은다. 죽었거나 사라진 것은 버린다.
	void RefreshEnemyList();

	// 월드 위치를 NDC로. 카메라 뒤면 false.
	bool ProjectToNdc(const APlayerController* PlayerController, const FVector& WorldLocation, FVector2D& OutNdc) const;

	bool HasLineOfSight(const AActor* Target) const;

	void PushToCollection(float Intensity) const;

	// 지금 재생 중인지. 재생 중이 아니면 MPC를 건드리지 않아 다른 효과와 충돌하지 않는다.
	bool bFlareActive = false;
	float ElapsedSinceTrigger = 0.f;
	float TimeUntilNextScan = 0.f;
	float TimeUntilEnemyRefresh = 0.f;
	FVector2D CurrentScreenUV = FVector2D(0.5f, 0.5f);
	float CurrentIntensityScale = 1.f;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AActor>> CachedEnemies;

	// 개체마다 최초 1회만 터뜨리기 위한 기록. 죽어서 사라져도 남지만 약참조라 누수는 없다.
	TSet<TWeakObjectPtr<AActor>> SeenEnemies;
};
