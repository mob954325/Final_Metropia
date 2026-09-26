#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaNiagaraEditorLibrary.generated.h"

class UNiagaraScript;
class UNiagaraSystem;

/** Editor Python bridges for operations not exposed by Niagara's reflected API. */
UCLASS()
class METROPIA_API UMetropiaNiagaraEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	UFUNCTION(BlueprintCallable, Category = "Metropia|Editor|Niagara")
	static void ConfigureSlowStateTag(class UGameplayEffect* Effect);

	/** Clears emitters in place so existing asset references remain valid. Does not save. */
	UFUNCTION(BlueprintCallable, Category = "Metropia|Editor|Niagara")
	static void ResetSystemEmitters(UNiagaraSystem* System);

	/** Waits for compilation and returns whether the resulting system can be instantiated. */
	UFUNCTION(BlueprintCallable, Category = "Metropia|Editor|Niagara")
	static bool CompileSystem(UNiagaraSystem* System);

	/** Lists graph input types and enum choices for version-aware Python configuration. */
	UFUNCTION(BlueprintCallable, Category = "Metropia|Editor|Niagara")
	static TMap<FString, FString> DescribeScriptInputs(UNiagaraScript* Script);
#endif
};
