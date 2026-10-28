/*
* [261022] 메뉴판 액터 C++ 클래스 추가 및 음식 게시판 위젯 RenderTarget 렌더링 구현
* [261022] RenderTarget을 에셋(RT_FoodBoard)으로 지정해 머티리얼이 직접 샘플링하도록 변경, 진단 코드 제거
* @date 2026-10-22
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaMenuBoardActor.generated.h"

class FWidgetRenderer;
class UMetropiaFoodBoardWidget;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

/**
 * @brief WBP_FoodBoardWidget을 RenderTarget 에셋에 그려 메뉴판 메시의 UV 영역에 표시하는 액터
 */
UCLASS()
class METROPIA_API AMetropiaMenuBoardActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaMenuBoardActor();

	// 음식 게시판 위젯을 다시 그려 RenderTarget에 반영한다.
	UFUNCTION(BlueprintCallable, Category = "Cooking|MenuBoard")
	void RefreshMenuBoard();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void BeginDestroy() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cooking|MenuBoard")
	TObjectPtr<UStaticMeshComponent> Menuboard;

	// BP_MenuBoardActor 클래스 디폴트에서 WBP_FoodBoardWidget을 지정한다. 행 이름과 카탈로그는 위젯 BP에서 정의한다.
	UPROPERTY(EditDefaultsOnly, Category = "Cooking|MenuBoard")
	TSubclassOf<UMetropiaFoodBoardWidget> FoodBoardWidgetClass;

	// 위젯을 그려 넣을 RenderTarget 에셋. M_MenuBoard_FoodBoard가 같은 에셋을 샘플링한다.
	UPROPERTY(EditDefaultsOnly, Category = "Cooking|MenuBoard")
	TObjectPtr<UTextureRenderTarget2D> FoodBoardRenderTarget;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaFoodBoardWidget> FoodBoardWidget;

	// 렌더 스레드의 작업이 끝난 뒤 해제하도록 BeginCleanup에 넘긴다.
	FWidgetRenderer* WidgetRenderer = nullptr;
};
