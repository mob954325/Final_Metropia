/*
* [261002] 주입된 상호작용 위젯 컨트롤러의 초기화 이벤트 추가
* [261002] PC 공유 위젯에서 사용할 액터의 데이터 컴포넌트 조회 추가
* @date 2026-10-02
*/

/**
 * @class : 월드에 배치된 액터가 플레이어의 F키 상호작용을 받기 위한 인터페이스입니다
 * @details :
 *				- IMetropiaInteractableInterface(플레이어 자신의 상호작용 몽타주 제공)와는 별개입니다
 *				- 상자, 레버, 미믹 몬스터처럼 "플레이어가 F키를 눌렀을 때 반응해야 하는 월드 오브젝트"가 구현합니다
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MetropiaWorldInteractableInterface.generated.h"

class UMetropiaInteractionWidgetController;
class UMetropiaInteractionDataComponent;

UINTERFACE(MinimalAPI)
class UMetropiaWorldInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

class METROPIA_API IMetropiaWorldInteractableInterface
{
	GENERATED_BODY()

public:
	// 기본 구현은 소유 액터의 데이터 컴포넌트를 조회한다.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction|Data")
	UMetropiaInteractionDataComponent* GetInteractionDataComponent() const;
	virtual UMetropiaInteractionDataComponent* GetInteractionDataComponent_Implementation() const;

	// 대상 액터에 등록된 컨트롤러를 한 번 전달받아 이름과 행동 내용을 설정한다.
	// [261002] 이전 액터별 컨트롤러 방식의 이벤트이며, PC 공유 표시 경로는 호출하지 않는다.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	void InitializeInteraction(UMetropiaInteractionWidgetController* InteractionController);
	virtual void InitializeInteraction_Implementation(UMetropiaInteractionWidgetController* InteractionController);

	// 플레이어가 F키로 상호작용했을 때 호출됩니다. 실제로 상호작용을 처리했으면 true를 반환합니다.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool TryWorldInteract(AActor* Interactor);
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void SetInteractionFocused(AActor* Interactor, bool bFocused);
};
