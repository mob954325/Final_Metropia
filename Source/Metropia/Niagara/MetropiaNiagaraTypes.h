#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NiagaraComponentPoolMethodEnum.h"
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

	// 엔진 나이아가라 풀로 컴포넌트를 재사용할지 여부. bAutoDestroy와 bAutoActivate가 둘 다 켜진 일회성 이펙트에만 적용된다.
	// 루프 이펙트(bAutoDestroy=false)는 이 값과 관계없이 풀을 쓰지 않는다. ( 261022 )
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bUsePooling = true;

	// 이 엔트리를 스폰할 때 넘길 풀링 방식. 반환된 컴포넌트를 호출자가 들고 있으면 bCallerAllowsPooling을 false로 준다.
	ENCPoolMethod GetPoolMethod(bool bCallerAllowsPooling = true) const
	{
		return bCallerAllowsPooling && bUsePooling && bAutoDestroy && bAutoActivate
			? ENCPoolMethod::AutoRelease
			: ENCPoolMethod::None;
	}
};
