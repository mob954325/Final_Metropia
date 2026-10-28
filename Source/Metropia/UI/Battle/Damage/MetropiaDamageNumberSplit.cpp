/*
* [261021] 데미지 숫자 분산 표시 설정 (KAN-1025)
* @date 2026-10-21
*/

#include "MetropiaDamageNumberSplit.h"

TArray<int32> FMetropiaDamageNumberSplit::Split(const int32 Total, FRandomStream& Random) const
{
	TArray<int32> Parts;
	if (!IsSplit() || Total <= 1)
	{
		Parts.Add(Total);
		return Parts;
	}

	const int32 Low = FMath::Max(1, FMath::CeilToInt(MinRatio * Total));
	const int32 High = FMath::Max(Low, FMath::FloorToInt(MaxRatio * Total));

	// 하한으로 다 못 채우면 개수를 줄이고, 상한으로도 모자라면 MaxCount까지 늘린다.
	int32 Num = Count;
	while (Num > 1 && Num * Low > Total)
	{
		--Num;
	}
	while (Num < FMath::Max(Count, MaxCount) && Num * High < Total)
	{
		++Num;
	}
	if (Num <= 1 || Num * Low > Total || Num * High < Total)
	{
		Parts.Add(Total);
		return Parts;
	}

	Parts.Init(Low, Num);
	int32 Remaining = Total - Num * Low;
	while (Remaining > 0)
	{
		// 아직 상한에 닿지 않은 칸 중 하나에 1~남은 여유만큼 더한다.
		TArray<int32, TInlineAllocator<8>> Open;
		for (int32 Index = 0; Index < Num; ++Index)
		{
			if (Parts[Index] < High)
			{
				Open.Add(Index);
			}
		}
		if (Open.IsEmpty())
		{
			break; // 위 판정상 오지 않는다
		}
		const int32 Pick = Open[Random.RandRange(0, Open.Num() - 1)];
		const int32 Room = FMath::Min(High - Parts[Pick], Remaining);
		const int32 Add = Random.RandRange(1, Room);
		Parts[Pick] += Add;
		Remaining -= Add;
	}
	return Parts;
}
