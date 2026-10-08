/**
 * @class : 수학과 관련된 스태틱 클래스를 저장하는 클래스
 * @authors : 이창진
*/

#include "MetropiaMathLibrary.h"

/**
 * @brief : 목표 위치를 바라보는 Yaw 회전값을 만듭니다
 * @details :
 *			캐릭터가 위나 아래로 기울지 않도록 Pitch와 Roll은 0으로 고정합니다
 *			Z축 높이는 무시해서 캐릭터가 위아래로 기울지 않게 합니다
 */
bool UMetropiaMathLibrary::TryMakeFacingRotation(const FVector& SourceLocation, const FVector& TargetLocation, FRotator& OutRotation)
{
	FVector Direction = TargetLocation - SourceLocation;
	Direction.Z = 0.f;
	if (Direction.IsNearlyZero())
	{
		return false;
	}

	OutRotation = Direction.Rotation();
	OutRotation.Pitch = 0.f;
	OutRotation.Roll = 0.f;
	return true;
}
