/**
 * @class : 수학과 관련된 스태틱 클래스를 저장하는 클래스
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaMathLibrary.generated.h"

struct FHitResult;
class APlayerController;

// 커서 트레이스 한 번을 식별하는 값. 같은 프레임 재사용 판정(UMetropiaMathLibrary::CanReuseCursorTrace)에 쓴다. ( 261016 )
struct FMetropiaCursorTraceKey
{
	uint64 Frame = 0;
	ECollisionChannel Channel = ECC_Visibility;
	FVector RayOrigin = FVector::ZeroVector;
	FVector RayDirection = FVector::ZeroVector;
	double TraceDistance = 0.0;
	// 맞은 컴포넌트의 그때 위치. 같은 프레임에 캐릭터가 움직여 조준판이 옮겨졌는지 본다.
	FTransform HitComponentTransform = FTransform::Identity;
	bool bHit = false;
};

UCLASS()
class METROPIA_API UMetropiaMathLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// 조준점을 지표면/캐릭터 기준에서 얼마나 위(가슴 높이)로 올릴지의 게임 공통 기본값.
	// 총알/레이저/캐릭터 회전이 같은 조준점을 쓰도록 하는 단일 기준값. 값을 바꾸면 세 시스템이 함께 따라온다.
	static constexpr float DefaultAimHeightOffset = 100.f;

	// 목표 위치를 바라보는 회전값을 계산합니다
	static bool TryMakeFacingRotation(const FVector& SourceLocation, const FVector& TargetLocation, FRotator& OutRotation);

	// 지형 높낮이 + 허공 조준을 모두 처리하는 하이브리드 조준점 계산.
	// 조준점을 항상 카메라→커서 광선 위에 두어(높이 평면과 교차) 총알/레이저/회전이 동일 지점을 공유하게 한다.
	static FVector CalculateHybridAimPosition(const FHitResult& CursorHit, float CharacterZ, float AimHeightOffset = DefaultAimHeightOffset);

	/**
	 * 카메라 셰이크를 뺀 시점으로 커서를 월드 광선으로 투영한다. ( KAN-944 )
	 *
	 * 사격마다 셰이크가 화면 시점을 흔들어, 평소 투영(DeprojectMousePositionToWorld)으로 잡은 조준점이
	 * 매 발마다 튀었고 그걸 따라가는 몸통/상체/레이저가 떨렸다. AMetropiaPlayerCameraManager가 남긴
	 * 셰이크 전 시점으로 투영해 조준을 셰이크와 떼어 놓는다. 그 매니저가 아니면 평소 투영으로 돌아간다.
	 */
	static bool DeprojectCursorWithoutCameraShake(const APlayerController* PlayerController, FVector& OutOrigin, FVector& OutDirection);

	// 위 광선으로 GetHitResultUnderCursor와 같은 트레이스를 한다. 몸통 회전/레이저/탄이 모두 이것으로 커서를 읽는다. ( KAN-944 )
	// 같은 프레임에 같은 광선이면 처음 쏜 결과를 그대로 돌려준다(CanReuseCursorTrace). 조준 중 프레임당 ~11번이던 트레이스가 1번이 된다. ( 261016 )
	static bool GetCursorHitWithoutCameraShake(const APlayerController* PlayerController, ECollisionChannel TraceChannel, FHitResult& OutHit);

	/**
	 * 같은 프레임에 먼저 쏜 커서 트레이스를 재사용해도 결과가 똑같은지. 월드 없이 테스트한다. ( 261016 )
	 * 커서 채널(MouseAim)이 막히는 것은 캐릭터 발밑 조준판뿐이라, 결과를 바꾸는 것은 광선과 그 판의 위치밖에 없다.
	 * 그래서 프레임·채널·광선(시작점, 방향, 길이)이 정확히 같고 맞은 판이 그 사이 안 움직였을 때만 재사용한다.
	 * 못 맞힌 결과는 재사용하지 않는다(판이 광선 앞으로 들어왔을 수 있다).
	 */
	static bool CanReuseCursorTrace(const FMetropiaCursorTraceKey& Cached, const FMetropiaCursorTraceKey& Request, const FTransform& CurrentHitComponentTransform);

	/**
	 * 2026-10-16 플레이어 게임 스레드 최적화(커서 트레이스 캐시, 스태미나 같은 값 쓰기 생략, 꺼진 빔 틱 끄기)를 쓰는지.
	 * 기본 1. 성능 비교(before/after)를 같은 빌드에서 재려고 둔 스위치다: -dpcvars=Metropia.Perf.PlayerOptimizations=0
	 */
	static bool ArePlayerOptimizationsEnabled();

	// 커서가 캐릭터 중심에서 이 반경(cm) 안이면 조준점을 쓰지 않고 방향만 쓴다. ( 260930 : KAN-825 )
	// 실제 값은 캐릭터 BP의 CloseAimRadius(Combat|Aim)에서 조절한다. 이건 그 기본값이다.
	static constexpr float DefaultCloseAimRadius = 150.f;

	// 반경 안쪽 가장자리에서 수평 방향이 조준 방향으로 넘어가는 띠의 폭(반경 대비 비율). 0이면 경계에서 즉시 전환. ( KAN-944 )
	static constexpr float DefaultCloseAimBlendRatio = 0.5f;

	// 가까운 조준일 때 총구에서 뻗을 거리(cm). 충분히 멀기만 하면 된다.
	static constexpr float CloseAimFarDistance = 5000.f;

	/**
	 * From에서 내려다본 pitch가 PitchDegrees인 점을 선분 LowPoint→HighPoint 위에서 찾는다. ( KAN-944 )
	 *
	 * 두 끝점을 카메라→커서 광선 위에 두면, 찾은 점도 그 광선 위라 그 점을 겨눈 레이저는 화면상 커서에서 끝난다.
	 * Low에서 High로 갈수록 pitch가 커진다고 본다(Low가 아래). 범위를 벗어나는 각도는 가까운 끝점으로 자르고 false.
	 */
	static bool FindPointOnSegmentAtPitch(
		const FVector& From, const FVector& LowPoint, const FVector& HighPoint, float PitchDegrees, FVector& OutPoint);

	// From에서 To를 내려다보는 pitch(도, 음수가 아래).
	static float PitchToward(const FVector& From, const FVector& To);

	/**
	 * 레이저가 커서에서 끝나려면 얼마나 뻗어야 하는지. ( KAN-944 )
	 *
	 * 레이저 선과 카메라→커서 광선이 가장 가까워지는 곳까지의 길이를 돌려준다. 그곳이 화면상 커서 위치다.
	 * 바닥은 레이저가 쓰는 탄 채널을 막지 않아, 이걸로 자르지 않으면 레이저가 커서를 지나 땅을 뚫고 나갔다.
	 * 두 선이 거의 평행하거나 레이저 뒤쪽에서 만나면 false(자르지 않는다). 방향은 정규화된 값을 넘긴다.
	 */
	static bool ComputeBeamLengthToCursorRay(
		const FVector& BeamStart, const FVector& BeamDirection,
		const FVector& CursorRayStart, const FVector& CursorRayDirection,
		float& OutLength);

	/**
	 * 근접 조준(0)에서 원거리 조준(1)으로 넘어가는 가중치. ( KAN-944 )
	 * 반경 밖은 1, 반경 안쪽 가장자리 띠(반경 x BlendRatio)에서 smoothstep으로 0까지 내려간다.
	 * 레이저/탄(ResolveMuzzleAimTarget)과 상체 pitch(AMetropiaCharacter)가 같은 가중치를 써야 총과 레이저가 갈라지지 않는다.
	 */
	static float ComputeCloseAimBlendAlpha(float CenterDistance, float CloseRadius, float BlendRatio = DefaultCloseAimBlendRatio);

	/**
	 * 총구에서 나가는 탄/레이저가 겨눌 지점. ( KAN-825, KAN-944 )
	 *
	 * 반경 밖은 넣은 조준점(가슴 높이 평면)을 그대로 돌려준다(레이저가 커서를 지난다).
	 * 반경 안에서 가슴 높이 조준점을 쓰면 총구 뒤나 아래로 꺾여 탄이 뒤로 나가거나 레이저가 커서 앞에서
	 * 바닥에 떨어졌다. 그래서 반경 안에서는 커서가 실제로 가리키는 지점(CursorPoint, 보통 바닥)을 겨눈다.
	 * 레이저가 정확히 커서 위치에서 끝난다. 두 점 모두 카메라→커서 광선 위에 있으므로, 가장자리 띠에서
	 * 둘을 섞어도 레이저는 화면상 커서를 지난다.
	 * CursorPoint가 없으면(커서를 못 읽음) 예전처럼 캐릭터 중심→커서 방향으로 총구 높이에서 수평으로 뻗는다.
	 *
	 * @param FallbackDirection 커서가 캐릭터 중심과 겹쳐 방향을 못 정할 때 쓸 방향(보통 캐릭터 정면)
	 * @param CursorPoint 커서가 실제로 가리키는 월드 지점. nullptr이면 수평 근접 규칙.
	 */
	static FVector ResolveMuzzleAimTarget(
		const FVector& AimPoint,
		const FVector& MuzzleLocation,
		const FVector& CharacterLocation,
		const FVector& FallbackDirection,
		float CloseRadius = DefaultCloseAimRadius,
		float BlendRatio = DefaultCloseAimBlendRatio,
		const FVector* CursorPoint = nullptr);
};
