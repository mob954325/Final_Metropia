/*
* [261028] 아이템 태그가 정확히 일치하는 공통 배경색 조회 구현
* @date 2026-10-28
*/

#include "MetropiaItemBackgroundColorDataAsset.h"

FLinearColor UMetropiaItemBackgroundColorDataAsset::GetBackgroundColor(const FGameplayTag ItemType) const
{
	if (ItemType.IsValid())
	{
		for (const FMetropiaItemBackgroundColorRule& Rule : ColorRules)
		{
			if (Rule.ItemTypes.HasTagExact(ItemType))
			{
				return Rule.BackgroundColor;
			}
		}
	}
	return DefaultBackgroundColor;
}
