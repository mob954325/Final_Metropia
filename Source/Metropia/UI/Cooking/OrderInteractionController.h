/*
* [261021] 손님 몸체와 주문 위젯의 호버 입력을 공통 원본으로 처리
* @date 2026-10-21
*/

/*
* [261021] HUD 소유 주문 상호작용 객체로 양쪽 위젯의 호버·사운드·서빙 요청 통합
* @date 2026-10-21
*/

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "OrderInteractionController.generated.h"

class APlayerController;
class AMetropiaCookingCustomerCharacter;
class UUserWidget;

struct FOrderInteractionSourceState
{
	TWeakObjectPtr<AMetropiaCookingCustomerCharacter> Customer;
	bool bHovered = false;
};

/** HUD가 보관하며, 같은 손님을 표시하는 화면 카드와 월드 아이콘을 조율한다. */
UCLASS()
class METROPIA_API UOrderInteractionController : public UObject
{
	GENERATED_BODY()

public:
	static UOrderInteractionController* GetForPlayer(APlayerController* PlayerController);
	virtual UWorld* GetWorld() const override;
	void RegisterSource(UObject* View, AMetropiaCookingCustomerCharacter* Customer);
	void UnregisterSource(UObject* View);
	void SetSourceHovered(UObject* View, bool bHovered);
	void RefreshCustomer(AMetropiaCookingCustomerCharacter* Customer);
	void PlaySelectSound(UObject* View);
	bool HasHeldFood() const;
	bool RequestServe(AMetropiaCookingCustomerCharacter* Customer);
	void Reset();

private:
	APlayerController* GetPlayerController() const;
	void ApplyHovered(UObject* View, bool bHovered);
	bool IsCustomerHovered(AMetropiaCookingCustomerCharacter* Customer) const;
	void PruneSources();

	TMap<TWeakObjectPtr<UObject>, FOrderInteractionSourceState> Sources;
};
