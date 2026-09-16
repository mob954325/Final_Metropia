#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "Templates/UniquePtr.h"

class FSpawnTabArgs;
class SDockTab;

/**
 * @brief 에디터 전용 Metropia 사운드 매니저 창 등록 클래스
 * @author 이성호
 */
class FMetropiaSoundManagerEditor
{
public:
	void Register();
	void Unregister();

private:
	TSharedRef<SDockTab> SpawnSoundManagerTab(const FSpawnTabArgs& SpawnTabArgs);
	void RegisterMenus();
	void OpenSoundManager();
};

#endif
