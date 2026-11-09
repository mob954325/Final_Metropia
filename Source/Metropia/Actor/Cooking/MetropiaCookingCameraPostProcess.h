/*
* [261105] 장사 레벨 후처리 외곽선 머티리얼을 레벨 시작 때 카메라에 미리 붙이는 함수 추가(KAN-1131)
* @date 2026-11-05
*/

#pragma once

#include "CoreMinimal.h"

class AActor;
class UMaterialInterface;

namespace MetropiaCookingCameraPostProcess
{
	/**
	 * @brief 후처리 머티리얼을 플레이어 뷰 타깃 카메라에 미리 붙인다. ( 261105 : KAN-1131 )
	 * @details 도마·재료 스포너 포커스 외곽선과 손님 호버 외곽선은 처음 포커스할 때 카메라에 붙는다.
	 *			처음 붙는 순간 셰이더를 준비하느라("Preparing Shaders") 한두 프레임 동안 다른 후처리(시야 비네트)가
	 *			빠져 화면 가장자리가 번쩍였다. 장사 도중이 아니라 레벨 시작 때 미리 붙여 그 순간을 앞으로 옮긴다.
	 *			외곽선은 스텐실을 쓴 메시에만 그려지고, 한 번 붙은 뒤에는 원래도 떼지 않으므로 미리 붙여도 보이는 것은 같다.
	 *			카메라가 아직 정해지지 않았으면 잠시 뒤 다시 시도한다. 후처리 머티리얼이 아니면 아무것도 하지 않는다.
	 */
	METROPIA_API void WarmUp(AActor* Owner, UMaterialInterface* Material);
}
