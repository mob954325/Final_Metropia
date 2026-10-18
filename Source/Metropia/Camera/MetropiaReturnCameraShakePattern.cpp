#include "MetropiaReturnCameraShakePattern.h"

#include "Camera/CameraShakeBase.h"
#include "MetropiaCameraShake.h"

// 엔진 합성 패턴은 ...Impl 함수를 private으로 막아 두어 Super로 부를 수 없다.
// 그래서 자식 순회는 엔진 UCompositeCameraShakePattern과 같은 방식으로 여기서 직접 한다.

namespace MetropiaReturnShake
{
	// 이보다 작은 잔여 오프셋은 돌아올 것이 없다고 본다. 쓸데없이 쉐이크가 오래 살아 있지 않게 한다.
	constexpr float NegligibleOffset = 0.01f;
}

float UMetropiaReturnCameraShakePattern::ComputeReturnWeight(float Elapsed, float InReturnTime)
{
	if (InReturnTime <= 0.f)
	{
		return 0.f;
	}

	const float Remaining = 1.f - FMath::Clamp(Elapsed / InReturnTime, 0.f, 1.f);
	return Remaining * Remaining;
}

float UMetropiaReturnCameraShakePattern::GetReturnTime() const
{
	return UMetropiaCameraShake::GetReturnTimeOf(GetShakeInstance());
}

void UMetropiaReturnCameraShakePattern::GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const
{
	// 자식 중 가장 긴 길이. 하나라도 끝없으면 끝없다.
	float Duration = 0.f;
	bool bInfinite = false;
	for (UCameraShakePattern* Pattern : ChildPatterns)
	{
		if (!Pattern)
		{
			continue;
		}

		FCameraShakeInfo ChildInfo;
		Pattern->GetShakePatternInfo(ChildInfo);
		if (ChildInfo.Duration.IsInfinite())
		{
			bInfinite = true;
			break;
		}
		Duration = FMath::Max(Duration, ChildInfo.Duration.Get());
	}

	// 정보용 길이에 돌아오는 시간을 더한다.
	OutInfo.Duration = bInfinite ? FCameraShakeDuration::Infinite() : FCameraShakeDuration(Duration + GetReturnTime());
}

void UMetropiaReturnCameraShakePattern::StartShakePatternImpl(const FCameraShakePatternStartParams& Params)
{
	for (UCameraShakePattern* Pattern : ChildPatterns)
	{
		if (Pattern)
		{
			Pattern->StartShakePattern(Params);
		}
	}

	// 연사로 같은 인스턴스가 재시작될 수 있다. 돌아오던 상태가 남으면 새 쉐이크가 묻힌다.
	ChildStates.Reset();
	ChildStates.SetNum(ChildPatterns.Num());
	for (int32 Index = 0; Index < ChildPatterns.Num(); ++Index)
	{
		ChildStates[Index].bDone = ChildPatterns[Index] == nullptr;
	}
	bStoppedImmediately = false;
}

void UMetropiaReturnCameraShakePattern::BeginChildReturn(FChildReturnState& State) const
{
	const bool bNothingToReturn =
		State.LocationOffset.IsNearlyZero(MetropiaReturnShake::NegligibleOffset)
		&& State.RotationOffset.IsNearlyZero(MetropiaReturnShake::NegligibleOffset)
		&& FMath::Abs(State.FOVOffset) <= MetropiaReturnShake::NegligibleOffset;

	State.Elapsed = 0.f;
	State.bReturning = GetReturnTime() > 0.f && !bNothingToReturn;
	State.bDone = !State.bReturning;
}

void UMetropiaReturnCameraShakePattern::UpdateShakePatternImpl(
	const FCameraShakePatternUpdateParams& Params,
	FCameraShakePatternUpdateResult& OutResult)
{
	UCameraShakeBase* ShakeInstance = GetShakeInstance();
	checkf(ShakeInstance, TEXT("Running a shake pattern without an outer shake instance"));

	if (ChildStates.Num() != ChildPatterns.Num())
	{
		ChildStates.SetNum(ChildPatterns.Num());
	}

	const float ReturnTime = GetReturnTime();

	// 자식마다 결과를 다음 자식에게 넘겨 쌓는다(엔진 합성 패턴과 같다). 끝난 자식은 남은 오프셋을 돌아오는 시간 동안 줄여 더한다.
	FCameraShakePatternUpdateParams ChildParams(Params);
	for (int32 Index = 0; Index < ChildPatterns.Num(); ++Index)
	{
		UCameraShakePattern* Pattern = ChildPatterns[Index];
		FChildReturnState& State = ChildStates[Index];
		if (!Pattern || State.bDone)
		{
			continue;
		}

		if (!State.bReturning)
		{
			if (!Pattern->IsFinished())
			{
				const FMinimalViewInfo Before = ChildParams.POV;

				FCameraShakePatternUpdateResult ChildResult;
				Pattern->UpdateShakePattern(ChildParams, ChildResult);

				if (!Pattern->IsFinished())
				{
					FCameraShakeApplyResultParams ApplyParams;
					ApplyParams.Scale = Params.GetTotalScale();
					ApplyParams.PlaySpace = ShakeInstance->GetPlaySpace();
					ApplyParams.UserPlaySpaceMatrix = ShakeInstance->GetUserPlaySpaceMatrix();
					ApplyParams.CameraManager = ShakeInstance->GetCameraManager();
					UCameraShakeBase::ApplyResult(ApplyParams, ChildResult, ChildParams.POV);

					// 이 자식이 이번 프레임에 만든 오프셋. 끝나는 순간 여기서부터 돌아온다.
					State.LocationOffset = ChildParams.POV.Location - Before.Location;
					State.RotationOffset = (ChildParams.POV.Rotation - Before.Rotation).GetNormalized();
					State.FOVOffset = ChildParams.POV.FOV - Before.FOV;
					continue;
				}
			}

			// 이번 프레임에 끝났다. 이 프레임 출력이 0으로 떨어지지 않게 바로 돌아오기를 시작한다.
			BeginChildReturn(State);
			if (State.bDone)
			{
				continue;
			}
		}

		State.Elapsed += Params.DeltaTime;
		const float Weight = ComputeReturnWeight(State.Elapsed, ReturnTime);
		ChildParams.POV.Location += State.LocationOffset * Weight;
		ChildParams.POV.Rotation += State.RotationOffset * Weight;
		ChildParams.POV.FOV += State.FOVOffset * Weight;

		if (State.Elapsed >= ReturnTime)
		{
			State.bReturning = false;
			State.bDone = true;
		}
	}

	OutResult.Location = ChildParams.POV.Location;
	OutResult.Rotation = ChildParams.POV.Rotation;
	OutResult.FOV = ChildParams.POV.FOV;
	OutResult.Flags = ECameraShakePatternUpdateResultFlags::ApplyAsAbsolute;
}

bool UMetropiaReturnCameraShakePattern::IsFinishedImpl() const
{
	if (bStoppedImmediately)
	{
		return true;
	}

	for (int32 Index = 0; Index < ChildPatterns.Num(); ++Index)
	{
		const UCameraShakePattern* Pattern = ChildPatterns[Index];
		if (!Pattern)
		{
			continue;
		}

		const bool bHasState = ChildStates.IsValidIndex(Index);
		if (bHasState && ChildStates[Index].bDone)
		{
			continue;
		}
		if (bHasState && ChildStates[Index].bReturning)
		{
			return false;
		}

		// 아직 도는 자식, 또는 막 끝나 다음 업데이트에서 돌아오기를 시작할 자식.
		if (!Pattern->IsFinished() || GetReturnTime() > 0.f)
		{
			return false;
		}
	}
	return true;
}

void UMetropiaReturnCameraShakePattern::StopShakePatternImpl(const FCameraShakePatternStopParams& Params)
{
	// 자식은 바로 멈추고, 돌아오는 건 이 패턴이 맡는다. 자식이 자기 블렌드 아웃을 따로 돌면 돌아오는 시간과 겹친다.
	FCameraShakePatternStopParams ChildParams(Params);
	ChildParams.bImmediately = true;
	for (UCameraShakePattern* Pattern : ChildPatterns)
	{
		if (Pattern)
		{
			Pattern->StopShakePattern(ChildParams);
		}
	}

	if (Params.bImmediately || GetReturnTime() <= 0.f)
	{
		bStoppedImmediately = true;
		return;
	}

	// 아직 돌던 자식은 마지막 오프셋에서 돌아오기 시작한다. 이미 돌아오던 자식은 그대로 이어 간다.
	for (FChildReturnState& State : ChildStates)
	{
		if (!State.bDone && !State.bReturning)
		{
			BeginChildReturn(State);
		}
	}
}
