#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "Templates/UniquePtr.h"

class FSpawnTabArgs;
class SDockTab;

/**
 * @brief 에디터 전용 Metropia 나이아가라 매니저 창 등록 클래스
 */
class FMetropiaNiagaraManagerEditor
{
public:
	void Register();
	void Unregister();

private:
	TSharedRef<SDockTab> SpawnNiagaraManagerTab(const FSpawnTabArgs& SpawnTabArgs);
	void RegisterMenus();
	void OpenNiagaraManager();
};

#endif
