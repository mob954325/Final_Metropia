/*
* [260915] DT2Frag 에디터 탭 등록을 MetropiaEditor 모듈로 이동
*/
// @date 2026-09-15

/**
 * @brief : Metropia
 * @authors : 이창진
 */

#include "Metropia.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR
#include "Audio/MetropiaSoundManagerEditor.h"
#include "Niagara/MetropiaNiagaraManagerEditor.h"
#endif

DEFINE_LOG_CATEGORY(LogMetropiaCombat);

class FMetropiaModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		FDefaultGameModuleImpl::StartupModule();

#if WITH_EDITOR
		SoundManagerEditor = MakeUnique<FMetropiaSoundManagerEditor>();
		SoundManagerEditor->Register();

		NiagaraManagerEditor = MakeUnique<FMetropiaNiagaraManagerEditor>();
		NiagaraManagerEditor->Register();

#endif
	}

	virtual void ShutdownModule() override
	{
#if WITH_EDITOR
		if (NiagaraManagerEditor.IsValid())
		{
			NiagaraManagerEditor->Unregister();
			NiagaraManagerEditor.Reset();
		}

		if (SoundManagerEditor.IsValid())
		{
			SoundManagerEditor->Unregister();
			SoundManagerEditor.Reset();
		}
#endif

		FDefaultGameModuleImpl::ShutdownModule();
	}

private:
#if WITH_EDITOR
	TUniquePtr<FMetropiaSoundManagerEditor> SoundManagerEditor;
	TUniquePtr<FMetropiaNiagaraManagerEditor> NiagaraManagerEditor;
#endif
};

IMPLEMENT_PRIMARY_GAME_MODULE(FMetropiaModule, Metropia, "Metropia");
