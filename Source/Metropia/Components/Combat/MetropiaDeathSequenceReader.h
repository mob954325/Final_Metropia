/*
* [261015] KAN-978 사망 연출 시퀀스의 곡선과 사망 애니메이션을 실제 시간으로 읽는 도우미
*/

#pragma once

#include "CoreMinimal.h"

class UAnimSequenceBase;
class UMovieSceneFloatSection;
class UMovieSceneSequence;

/**
 * @brief 사망 연출 시퀀스를 "재생하지 않고" 읽는다
 * @details
 *		Level Sequence는 재생 속도에 세상 시간 배율이 곱해져서, 시간을 0으로 내리는 곡선이 자기 자신을 멈춘다.
 *		그래서 연출 쪽이 실제 경과 시간으로 곡선 채널 값을 직접 꺼내 쓴다. 세상이 멈춰도 연출은 계속 진행된다.
 *
 *		곡선은 AMetropiaDeathPresentationTrack의 프로퍼티 이름으로 찾는다(어느 바인딩이든 상관없다).
 *		곡선이 없으면 예전 코드와 같은 1초 smoothstep으로 대신한다.
 */
struct METROPIA_API FMetropiaDeathSequenceReader
{
	explicit FMetropiaDeathSequenceReader(const UMovieSceneSequence* InSequence);

	// 진행도(0~1). 곡선이 있으면 그 값, 없으면 Smoothstep(Seconds / 1초).
	float Progress(FName PropertyName, double Seconds) const;

	// 그 곡선이 목표에 도달하는 시간(마지막 키, 초). 곡선이 없으면 1초.
	double CurveEndSeconds(FName PropertyName) const;

	// 연출이 끝나 결과창을 띄우는 시간(재생 범위 끝, 초). 시퀀스가 없으면 예전과 같은 1.5초.
	double EndSeconds() const;

	// 시퀀스에 넣은 사망 애니메이션(첫 스켈레탈 애니메이션 섹션). 없으면 nullptr.
	UAnimSequenceBase* DeathAnimation() const;
	double DeathAnimationStartSeconds() const;
	float DeathAnimationPlayRate() const;

	// 예전 코드의 SmoothAlpha = A*A*(3-2A). A는 0~1로 자른다.
	static float Smoothstep(float Alpha);

	/**
	 * 실제 경과 시간에 사망 모션이 있어야 할 위치(초). 세상 시간 정지와 상관없이 진행한다. ( KAN-978 )
	 * 시작 전에는 0, 끝을 넘으면 마지막 프레임(쓰러진 자세)에 머문다.
	 */
	static double ComputeAnimationPosition(double ElapsedSeconds, double StartSeconds, float PlayRate, double AnimationLength);

private:
	const UMovieSceneFloatSection* FindCurve(FName PropertyName) const;

	TWeakObjectPtr<const UMovieSceneSequence> Sequence;
};
