#include "MetropiaFireCameraShake.h"

#include "MetropiaReturnCameraShakePattern.h"
#include "Shakes/WaveOscillatorCameraShakePattern.h"

UMetropiaDirectionalCameraShakePattern::UMetropiaDirectionalCameraShakePattern(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

float UMetropiaDirectionalCameraShakePattern::ComputeOffsetAlpha(float Elapsed, float InDuration)
{
	if (InDuration <= 0.f)
	{
		// 흔들 시간이 없다는 뜻이다. 배율을 0으로 둬서 카메라를 밀어놓고 못 돌아오는 상태를 막는다.
		return 0.f;
	}

	return FMath::Clamp(1.f - Elapsed / InDuration, 0.f, 1.f);
}

float UMetropiaDirectionalCameraShakePattern::GetEffectiveDuration() const
{
	const float ReturnTime = UMetropiaCameraShake::GetReturnTimeOf(GetShakeInstance());
	return ReturnTime > 0.f ? ReturnTime : Duration;
}

void UMetropiaDirectionalCameraShakePattern::GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const
{
	OutInfo.Duration = FCameraShakeDuration(GetEffectiveDuration());
}

void UMetropiaDirectionalCameraShakePattern::StartShakePatternImpl(const FCameraShakePatternStartParams& Params)
{
	// 연사로 같은 인스턴스가 재시작될 수 있다. 그때 경과 시간이 남아 있으면 첫 프레임부터 감쇠된 값이 나온다.
	ElapsedTime = 0.f;
	bReachedEnd = false;
}

void UMetropiaDirectionalCameraShakePattern::UpdateShakePatternImpl(
	const FCameraShakePatternUpdateParams& Params,
	FCameraShakePatternUpdateResult& OutResult)
{
	// 지난 프레임에 이미 0까지 돌아왔으면 이번에 끝낸다. 0인 프레임을 한 번은 화면에 내보내야
	// 끝나는 순간의 잔여 오프셋이 남지 않는다(남으면 루트 패턴이 그것을 또 한 번 돌려보낸다). ( KAN-968 )
	if (ElapsedTime >= GetEffectiveDuration())
	{
		bReachedEnd = true;
	}

	ElapsedTime += Params.DeltaTime;

	// 로컬 +X로만 민다. 이 로컬 축을 어느 월드 방향으로 돌릴지는
	// StartCameraShake에 넘긴 PlaySpace(UserDefined) + UserPlaySpaceRot이 결정한다.
	// 스케일(ScaleMultiplier)은 베이스 클래스가 GetTotalScale로 자동 적용하므로 여기서 곱하지 않는다.
	OutResult.Location = FVector(Amplitude * ComputeOffsetAlpha(ElapsedTime, GetEffectiveDuration()), 0.f, 0.f);
}

bool UMetropiaDirectionalCameraShakePattern::IsFinishedImpl() const
{
	return bReachedEnd;
}

UMetropiaFireCameraShake::UMetropiaFireCameraShake(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 방향 성분. 에임 반대쪽으로 밀어낸다.
	UMetropiaDirectionalCameraShakePattern* DirectionalPattern =
		ObjectInitializer.CreateDefaultSubobject<UMetropiaDirectionalCameraShakePattern>(this, TEXT("DirectionalPattern"));

	// 결 성분. 축별 진폭/주파수, 회전, FOV를 기획이 만질 수 있도록 열어둔다.
	UWaveOscillatorCameraShakePattern* DetailPattern =
		ObjectInitializer.CreateDefaultSubobject<UWaveOscillatorCameraShakePattern>(this, TEXT("DetailPattern"));

	// 기본은 꺼둔다. 진폭이 0이면 결 성분이 결과에 아무것도 더하지 않아,
	// 켜기 전까지는 방향 성분만 있던 기존 동작과 동일하다.
	for (FWaveOscillator* Oscillator : {
			&DetailPattern->X, &DetailPattern->Y, &DetailPattern->Z,
			&DetailPattern->Pitch, &DetailPattern->Yaw, &DetailPattern->Roll,
			&DetailPattern->FOV })
	{
		Oscillator->Amplitude = 0.f;

		// 엔진 기본값 Random을 그대로 두면 발사마다 위상이 달라진다.
		// KAN-603이 없애라고 한 "랜덤하게 흔들린다"가 여기서 다시 생긴다.
		Oscillator->InitialOffsetType = EInitialWaveOscillatorOffsetType::Zero;
	}

	// 방향 성분과 길이를 맞춘다. 부모 기본값 1초를 두면 진폭 0인 채로 쉐이크가 계속 살아 있다.
	DetailPattern->Duration = DirectionalPattern->Duration;
	DetailPattern->BlendInTime = 0.f;
	DetailPattern->BlendOutTime = 0.f;

	// 루트는 합성 패턴을 상속한 복귀 패턴이다. 이름을 그대로 둬서 기존 BP 애셋의 자식 목록과 값이 그대로 붙는다. ( KAN-968 )
	UMetropiaReturnCameraShakePattern* CompositePattern =
		ObjectInitializer.CreateDefaultSubobject<UMetropiaReturnCameraShakePattern>(this, TEXT("CompositePattern"));
	CompositePattern->ChildPatterns.Add(DirectionalPattern);
	CompositePattern->ChildPatterns.Add(DetailPattern);

	// BP 애셋 없이도 이 클래스를 노티파이에 바로 지정할 수 있게 코드에서 물려준다.
	SetRootShakePattern(CompositePattern);
}
