/*
* [261106] 손님 인내심 만료음(SFX_CustomerPatienceOut) 추가
* [261106] 손님 주문음(SFX_CustomerOrder), 서빙 실패음(SFX_ServeFail), 장사 지하철 환경음(AMB_Subway) 추가
* [261006] BGM_Main을 영업 전/미니게임 중 BGM(BGM_Before/BGM_After)으로 분리
* @date 2026-10-06
*/
#include "MetropiaCookingSoundIds.h"

namespace MetropiaCookingSoundIds
{
	const FName BGM_Before(TEXT("BGM_Cooking_Before"));
	const FName BGM_After(TEXT("BGM_Cooking_After"));
	const FName AMB_Kitchen(TEXT("AMB_Cooking_Kitchen"));
	const FName AMB_Subway(TEXT("AMB_Cooking_Subway"));
	const FName SFX_FridgeOpen(TEXT("SFX_Cook_FridgeOpen"));
	const FName SFX_Chop(TEXT("SFX_Cook_Chop"));
	const FName SFX_StoveStart(TEXT("SFX_Cook_StoveStart"));
	const FName SFX_StoveDone(TEXT("SFX_Cook_StoveDone"));
	const FName SFX_Throw(TEXT("SFX_Cook_Throw"));
	const FName SFX_ServeSuccess(TEXT("SFX_Cook_ServeSuccess"));
	const FName SFX_ServeFail(TEXT("SFX_Cook_ServeFail"));
	const FName SFX_CoinGain(TEXT("SFX_Cook_CoinGain"));
	const FName SFX_CustomerArrive(TEXT("SFX_Cook_CustomerArrive"));
	const FName SFX_CustomerOrder(TEXT("SFX_Cook_CustomerOrder"));
	const FName SFX_CustomerPatienceOut(TEXT("SFX_Cook_CustomerPatienceOut"));
	const FName UI_IngredientSelect(TEXT("UI_Cook_IngredientSelect"));
	const FName UI_DayEnd(TEXT("UI_Cook_DayEnd"));
	const FName UI_Interaction(TEXT("UI_Interaction"));
	const FName UI_Select(TEXT("UI_Select"));
	const FName UI_Hover(TEXT("UI_Hover"));
}
