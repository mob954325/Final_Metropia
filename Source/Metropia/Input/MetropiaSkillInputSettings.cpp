#include "MetropiaSkillInputSettings.h"

#include "Metropia/Tags/FMetropiaGameplayTags.h"

bool UMetropiaSkillInputSettings::IsInputTagBlocked(const FGameplayTag& InputTag)
{
	if (GetDefault<UMetropiaSkillInputSettings>()->bEnableSkillKeys2And3)
	{
		return false;
	}

	const FMetropiaGameplayTags& GameplayTags = FMetropiaGameplayTags::Get();
	return InputTag.MatchesTagExact(GameplayTags.InputTag_2) || InputTag.MatchesTagExact(GameplayTags.InputTag_3);
}
