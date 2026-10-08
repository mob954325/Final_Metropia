/**
 * @brief : Metropia
 * @authors : 이창진
 */

#include "Metropia.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR
#include "Audio/MetropiaSoundManagerEditor.h"
#include "Niagara/MetropiaNiagaraManagerEditor.h"
#include "Utility/DT2Frag/DT2FragToolTab.h"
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

		DT2FragToolTab = MakeUnique<FDT2FragToolTab>();
		DT2FragToolTab->Register();
#endif
	}

	virtual void ShutdownModule() override
	{
#if WITH_EDITOR
		if (DT2FragToolTab.IsValid())
		{
			DT2FragToolTab->Unregister();
			DT2FragToolTab.Reset();
		}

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
	TUniquePtr<FDT2FragToolTab> DT2FragToolTab;
#endif
};

IMPLEMENT_PRIMARY_GAME_MODULE(FMetropiaModule, Metropia, "Metropia");
