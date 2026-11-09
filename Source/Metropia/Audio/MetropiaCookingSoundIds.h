/*
* [261106] 손님 인내심 만료음(SFX_CustomerPatienceOut) 추가
* [261106] 손님 주문음(SFX_CustomerOrder), 서빙 실패음(SFX_ServeFail), 장사 지하철 환경음(AMB_Subway) 추가
* [261006] BGM_Main을 영업 전/미니게임 중 BGM(BGM_Before/BGM_After)으로 분리
* @date 2026-10-06
*/
#pragma once

#include "CoreMinimal.h"

/**
 * @brief 요리(경영) 레벨 SoundId 상수 모음.
 * @details 문자열을 호출부마다 직접 쓰면 오타를 컴파일 타임에 못 잡는다.
 *          이름은 sound-manifest.csv의 id와 반드시 같아야 한다(네이밍 삼위일체).
 */
namespace MetropiaCookingSoundIds
{
	extern METROPIA_API const FName BGM_Before;
	extern METROPIA_API const FName BGM_After;
	extern METROPIA_API const FName AMB_Kitchen;
	extern METROPIA_API const FName AMB_Subway;
	extern METROPIA_API const FName SFX_FridgeOpen;
	extern METROPIA_API const FName SFX_Chop;
	extern METROPIA_API const FName SFX_StoveStart;
	extern METROPIA_API const FName SFX_StoveDone;
	extern METROPIA_API const FName SFX_Throw;
	extern METROPIA_API const FName SFX_ServeSuccess;
	extern METROPIA_API const FName SFX_ServeFail;
	extern METROPIA_API const FName SFX_CoinGain;
	extern METROPIA_API const FName SFX_CustomerArrive;
	extern METROPIA_API const FName SFX_CustomerOrder;
	extern METROPIA_API const FName SFX_CustomerPatienceOut;
	extern METROPIA_API const FName UI_IngredientSelect;
	extern METROPIA_API const FName UI_DayEnd;
	extern METROPIA_API const FName UI_Interaction;
	extern METROPIA_API const FName UI_Select;
	extern METROPIA_API const FName UI_Hover;
}
