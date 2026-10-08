/*
* [261002] 액터의 상호작용 표시 이름과 행동 설명을 보관하는 데이터 컴포넌트 추가
* @date 2026-10-02
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaInteractionDataComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMetropiaInteractionDataChanged);

/**
 * @brief 액터별 표시 데이터만 보관하며, 위젯 생성과 표시는 PC 컨트롤러가 담당한다.
 */
UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaInteractionDataComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaInteractionDataComponent();

	UFUNCTION(BlueprintPure, Category="Interaction|Data")
	FText GetTargetName() const { return TargetDisplayName; }

	UFUNCTION(BlueprintPure, Category="Interaction|Data")
	TArray<FText> GetInteractionActions() const { return InteractionActionTexts; }

	UFUNCTION(BlueprintCallable, Category="Interaction|Data")
	void SetTargetName(const FText& InTargetName);

	UFUNCTION(BlueprintCallable, Category="Interaction|Data")
	void SetInteractionActions(const TArray<FText>& InActionTexts);

	UFUNCTION(BlueprintCallable, Category="Interaction|Data")
	void SetInteractionData(const FText& InTargetName, const TArray<FText>& InActionTexts);

	UFUNCTION(BlueprintCallable, Category="Interaction|Data")
	void ClearInteractionData();

	UPROPERTY(BlueprintAssignable, Category="Interaction|Data")
	FOnMetropiaInteractionDataChanged OnInteractionDataChanged;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction|Data",
		meta=(AllowPrivateAccess="true", DisplayName="대상 이름"))
	FText TargetDisplayName;

	// 설명은 전달된 순서대로 행동 바의 목록에 표시한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction|Data",
		meta=(AllowPrivateAccess="true", DisplayName="상호작용 설명 목록"))
	TArray<FText> InteractionActionTexts;
};
