#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MetropiaNiagaraTypes.generated.h"

class UNiagaraSystem;

/**
 * @brief 나이아가라 데이터 구조체
 * @author 이성호
 */
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaNiagaraEntry
{
	GENERATED_BODY()

	// 나이아가라 식별 태그
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag NiagaraTag = FGameplayTag();

	// 실제 나이아가라 시스템 에셋
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UNiagaraSystem> NiagaraSystem = nullptr;

	// 스폰 스케일
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FVector Scale = FVector(1.0f);

	// 재생 완료 시 컴포넌트 자동 파괴 여부
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bAutoDestroy = true;

	// 스폰 즉시 활성화 여부
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bAutoActivate = true;
};
