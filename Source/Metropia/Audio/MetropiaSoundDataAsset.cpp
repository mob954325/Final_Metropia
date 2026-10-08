#include "MetropiaSoundDataAsset.h"

int32 UMetropiaSoundDataAsset::GetDefaultChannelCount(EMetropiaSoundCategory Category)
{
	switch (Category)
	{
	case EMetropiaSoundCategory::BGM:
		return 2;	// 크로스페이드 중 이전/다음 곡이 겹친다.
	case EMetropiaSoundCategory::AMB:
		return 2;
	case EMetropiaSoundCategory::SFX:
		return 8;
	case EMetropiaSoundCategory::UI:
		return 4;
	case EMetropiaSoundCategory::System:
		return 4;
	default:
		return 8;
	}
}

int32 UMetropiaSoundDataAsset::GetChannelCount(EMetropiaSoundCategory Category) const
{
	if (const int32* Found = ChannelCounts.Find(Category))
	{
		return FMath::Clamp(*Found, MinChannelCount, MaxChannelCount);
	}

	return GetDefaultChannelCount(Category);
}

void UMetropiaSoundDataAsset::SetChannelCount(EMetropiaSoundCategory Category, int32 InChannelCount)
{
	ChannelCounts.Add(Category, FMath::Clamp(InChannelCount, MinChannelCount, MaxChannelCount));
}
