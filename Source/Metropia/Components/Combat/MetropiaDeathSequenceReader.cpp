#include "MetropiaDeathSequenceReader.h"

#include "Animation/AnimSequenceBase.h"
#include "MovieScene.h"
#include "MovieSceneSequence.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Sections/MovieSceneSkeletalAnimationSection.h"
#include "Tracks/MovieSceneFloatTrack.h"

namespace MetropiaDeathSequence
{
	// 예전 코드 값. 곡선이나 시퀀스가 없을 때 그대로 쓴다.
	constexpr double LegacyCurveSeconds = 1.0;
	constexpr double LegacyEndSeconds = 1.5;

	const UMovieScene* GetMovieScene(const TWeakObjectPtr<const UMovieSceneSequence>& Sequence)
	{
		return Sequence.IsValid() ? Sequence->GetMovieScene() : nullptr;
	}

	const UMovieSceneSkeletalAnimationSection* FindAnimationSection(const UMovieScene* MovieScene)
	{
		if (!MovieScene)
		{
			return nullptr;
		}

		for (const FMovieSceneBinding& Binding : MovieScene->GetBindings())
		{
			for (const UMovieSceneTrack* Track : Binding.GetTracks())
			{
				for (const UMovieSceneSection* Section : Track ? Track->GetAllSections() : TArray<UMovieSceneSection*>())
				{
					const UMovieSceneSkeletalAnimationSection* AnimSection = Cast<UMovieSceneSkeletalAnimationSection>(Section);
					if (AnimSection && AnimSection->IsActive() && AnimSection->Params.Animation)
					{
						return AnimSection;
					}
				}
			}
		}
		return nullptr;
	}
}

FMetropiaDeathSequenceReader::FMetropiaDeathSequenceReader(const UMovieSceneSequence* InSequence)
	: Sequence(InSequence)
{
}

float FMetropiaDeathSequenceReader::Smoothstep(float Alpha)
{
	const float A = FMath::Clamp(Alpha, 0.f, 1.f);
	return A * A * (3.f - 2.f * A);
}

double FMetropiaDeathSequenceReader::ComputeAnimationPosition(
	double ElapsedSeconds, double StartSeconds, float PlayRate, double AnimationLength)
{
	return FMath::Clamp((ElapsedSeconds - StartSeconds) * PlayRate, 0.0, FMath::Max(0.0, AnimationLength));
}

const UMovieSceneFloatSection* FMetropiaDeathSequenceReader::FindCurve(FName PropertyName) const
{
	const UMovieScene* MovieScene = MetropiaDeathSequence::GetMovieScene(Sequence);
	if (!MovieScene)
	{
		return nullptr;
	}

	for (const FMovieSceneBinding& Binding : MovieScene->GetBindings())
	{
		for (const UMovieSceneTrack* Track : Binding.GetTracks())
		{
			const UMovieSceneFloatTrack* FloatTrack = Cast<UMovieSceneFloatTrack>(Track);
			if (!FloatTrack || FloatTrack->GetPropertyName() != PropertyName || FloatTrack->IsEvalDisabled())
			{
				continue;
			}

			for (const UMovieSceneSection* Section : FloatTrack->GetAllSections())
			{
				const UMovieSceneFloatSection* FloatSection = Cast<UMovieSceneFloatSection>(Section);
				if (FloatSection && FloatSection->IsActive() && FloatSection->GetChannel().GetNumKeys() > 0)
				{
					return FloatSection;
				}
			}
		}
	}
	return nullptr;
}

float FMetropiaDeathSequenceReader::Progress(FName PropertyName, double Seconds) const
{
	const UMovieSceneFloatSection* Curve = FindCurve(PropertyName);
	if (!Curve)
	{
		return Smoothstep(static_cast<float>(Seconds / MetropiaDeathSequence::LegacyCurveSeconds));
	}

	const FFrameRate Resolution = MetropiaDeathSequence::GetMovieScene(Sequence)->GetTickResolution();
	float Value = 0.f;
	Curve->GetChannel().Evaluate(FMath::Max(0.0, Seconds) * Resolution, Value);
	return FMath::Clamp(Value, 0.f, 1.f);
}

double FMetropiaDeathSequenceReader::CurveEndSeconds(FName PropertyName) const
{
	const UMovieSceneFloatSection* Curve = FindCurve(PropertyName);
	if (!Curve)
	{
		return MetropiaDeathSequence::LegacyCurveSeconds;
	}

	const FFrameRate Resolution = MetropiaDeathSequence::GetMovieScene(Sequence)->GetTickResolution();
	const TArrayView<const FFrameNumber> Times = Curve->GetChannel().GetTimes();
	return Times.Num() > 0 ? Resolution.AsSeconds(Times.Last()) : MetropiaDeathSequence::LegacyCurveSeconds;
}

double FMetropiaDeathSequenceReader::EndSeconds() const
{
	const UMovieScene* MovieScene = MetropiaDeathSequence::GetMovieScene(Sequence);
	if (!MovieScene)
	{
		return MetropiaDeathSequence::LegacyEndSeconds;
	}

	const TRange<FFrameNumber> Range = MovieScene->GetPlaybackRange();
	if (!Range.HasUpperBound())
	{
		return MetropiaDeathSequence::LegacyEndSeconds;
	}
	return MovieScene->GetTickResolution().AsSeconds(Range.GetUpperBoundValue());
}

UAnimSequenceBase* FMetropiaDeathSequenceReader::DeathAnimation() const
{
	const UMovieSceneSkeletalAnimationSection* Section =
		MetropiaDeathSequence::FindAnimationSection(MetropiaDeathSequence::GetMovieScene(Sequence));
	return Section ? Section->Params.Animation.Get() : nullptr;
}

double FMetropiaDeathSequenceReader::DeathAnimationStartSeconds() const
{
	const UMovieScene* MovieScene = MetropiaDeathSequence::GetMovieScene(Sequence);
	const UMovieSceneSkeletalAnimationSection* Section = MetropiaDeathSequence::FindAnimationSection(MovieScene);
	if (!Section || !Section->HasStartFrame())
	{
		return 0.0;
	}
	return FMath::Max(0.0, MovieScene->GetTickResolution().AsSeconds(Section->GetInclusiveStartFrame()));
}

float FMetropiaDeathSequenceReader::DeathAnimationPlayRate() const
{
	const UMovieSceneSkeletalAnimationSection* Section =
		MetropiaDeathSequence::FindAnimationSection(MetropiaDeathSequence::GetMovieScene(Sequence));
	if (!Section || Section->Params.PlayRate.GetType() != EMovieSceneTimeWarpType::FixedPlayRate)
	{
		return 1.f;
	}
	return FMath::Max(0.01f, Section->Params.PlayRate.AsFixedPlayRateFloat());
}
