#include "MetropiaNiagaraEditorLibrary.h"

#if WITH_EDITOR
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "NiagaraGraph.h"
#include "NiagaraScript.h"
#include "NiagaraScriptSource.h"
#include "NiagaraSystem.h"

void UMetropiaNiagaraEditorLibrary::ConfigureSlowStateTag(UGameplayEffect* Effect)
{
	if (!IsValid(Effect)) return;
	Effect->Modify();
	auto& Component = Effect->FindOrAddComponent<UTargetTagsGameplayEffectComponent>();
	Component.Modify();
	FInheritedTagContainer Tags = Component.GetConfiguredTargetTagChanges();
	Tags.Added.AddTag(FGameplayTag::RequestGameplayTag(TEXT("State.Debuff.Slow")));
	Component.SetAndApplyTargetTagChanges(Tags);
}

void UMetropiaNiagaraEditorLibrary::ResetSystemEmitters(UNiagaraSystem* System)
{
	if (!IsValid(System))
	{
		return;
	}
	System->Modify();
	TSet<FGuid> Handles;
	for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
	{
		Handles.Add(Handle.GetId());
	}
	System->RemoveEmitterHandlesById(Handles);
}

bool UMetropiaNiagaraEditorLibrary::CompileSystem(UNiagaraSystem* System)
{
	if (!IsValid(System))
	{
		return false;
	}
	System->RequestCompile(false);
	System->WaitForCompilationComplete(true, false);
	return System->IsValid() && System->IsReadyToRun();
}

TMap<FString, FString> UMetropiaNiagaraEditorLibrary::DescribeScriptInputs(UNiagaraScript* Script)
{
	TMap<FString, FString> Inputs;
	const UNiagaraScriptSource* Source = Script ? Cast<UNiagaraScriptSource>(Script->GetLatestSource()) : nullptr;
	if (!Source || !Source->NodeGraph)
	{
		return Inputs;
	}
	for (const auto& Pair : Source->NodeGraph->GetAllMetaData())
	{
		const FNiagaraVariable& Variable = Pair.Key;
		FString Description = Variable.GetType().GetName();
		if (const UEnum* Enum = Variable.GetType().GetEnum())
		{
			Description += TEXT(" [");
			for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
			{
				Description += Enum->GetDisplayNameTextByIndex(Index).ToString() + TEXT("; ");
			}
			Description += TEXT("]");
		}
		Inputs.Add(Variable.GetName().ToString(), Description);
	}
	return Inputs;
}
#endif
