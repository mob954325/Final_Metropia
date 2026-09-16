/*
* [260915] MetropiaEditor 모듈 구현
*/
// @date 2026-09-15

#include "Modules/ModuleManager.h"

#include "DT2Frag/DT2FragToolTab.h"

class FMetropiaEditorModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		FDefaultModuleImpl::StartupModule();

		DT2FragToolTab = MakeUnique<FDT2FragToolTab>();
		DT2FragToolTab->Register();
	}

	virtual void ShutdownModule() override
	{
		if (DT2FragToolTab.IsValid())
		{
			DT2FragToolTab->Unregister();
			DT2FragToolTab.Reset();
		}

		FDefaultModuleImpl::ShutdownModule();
	}

private:
	TUniquePtr<FDT2FragToolTab> DT2FragToolTab;
};

IMPLEMENT_MODULE(FMetropiaEditorModule, MetropiaEditor)
