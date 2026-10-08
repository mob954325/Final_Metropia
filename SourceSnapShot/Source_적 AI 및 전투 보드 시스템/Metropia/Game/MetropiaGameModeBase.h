/**
 * @class : 블루프린트로 만들어 관리하기 위한 게임모드 클래스
 * @authors : 이창진
 */


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MetropiaGameModeBase.generated.h"
UCLASS()
class METROPIA_API AMetropiaGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
};
