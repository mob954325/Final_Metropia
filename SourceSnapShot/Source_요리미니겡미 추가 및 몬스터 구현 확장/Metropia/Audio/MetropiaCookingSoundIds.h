#pragma once

#include "CoreMinimal.h"

/**
 * @brief 요리(경영) 레벨 SoundId 상수 모음.
 * @details 문자열을 호출부마다 직접 쓰면 오타를 컴파일 타임에 못 잡는다.
 *          이름은 sound-manifest.csv의 id와 반드시 같아야 한다(네이밍 삼위일체).
 */
namespace MetropiaCookingSoundIds
{
	extern METROPIA_API const FName BGM_Main;
	extern METROPIA_API const FName AMB_Kitchen;
	extern METROPIA_API const FName SFX_FridgeOpen;
	extern METROPIA_API const FName SFX_Chop;
	extern METROPIA_API const FName SFX_StoveStart;
	extern METROPIA_API const FName SFX_StoveDone;
	extern METROPIA_API const FName SFX_Throw;
	extern METROPIA_API const FName SFX_ServeSuccess;
	extern METROPIA_API const FName SFX_CoinGain;
	extern METROPIA_API const FName SFX_CustomerArrive;
	extern METROPIA_API const FName UI_IngredientSelect;
	extern METROPIA_API const FName UI_DayEnd;
}
