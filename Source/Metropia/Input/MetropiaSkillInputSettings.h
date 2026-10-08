/**
 * @class : 스킬 키 켜기/끄기 전역 세팅인 UMetropiaSkillInputSettings 클래스. Base Class는 UDeveloperSettings
 * @authors : 이창진
 * @details : 에디터의 프로젝트 세팅 > Game > Metropia Skill Input Settings 에서 켜고 끈다.
 *
 * [261002] KAN-865 : 수류탄을 Q로 옮기면서 2번(BulletRain), 3번(CommonSkill) 키를 막아 둔다.
 * 어빌리티와 키 매핑은 그대로 두고 입력만 끊는 것이라, 체크 하나로 원래대로 돌릴 수 있다.
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaSkillInputSettings.generated.h"

struct FGameplayTag;

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Metropia Skill Input Settings"))
class METROPIA_API UMetropiaSkillInputSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// 켜면 2번(BulletRain), 3번(CommonSkill) 키가 다시 동작한다. 기본은 꺼져 있다. ( KAN-865 )
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Skill Input")
	bool bEnableSkillKeys2And3 = false;

	// 이 입력 태그가 지금 막혀 있는지. ASC가 키 입력을 어빌리티로 넘기기 전에 묻는다.
	static bool IsInputTagBlocked(const FGameplayTag& InputTag);
};
