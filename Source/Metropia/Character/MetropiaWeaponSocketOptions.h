/*
* [261022] 무기 Fragment의 부착 소켓 드롭다운 목록 (KAN-1031)
* @date 2026-10-22
*/

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MetropiaWeaponSocketOptions.generated.h"

/**
 * @class : 무기 부착 소켓 고르기 목록
 * @detail : FInv_WeaponMeshFragment::AttachSocketName의 GetOptions로 쓴다. 플레이어(Byori) 스켈레톤의 소켓 이름을 돌려준다.
 *           무기 위치는 스켈레톤 소켓(Weapon_wp_003 등)에서 눈으로 보며 맞추고, 아이템 BP에서는 소켓만 고른다.
 * @author 이창진
 */
UCLASS()
class METROPIA_API UMetropiaWeaponSocketOptions : public UObject
{
	GENERATED_BODY()

public:
	// 무기 소켓(Weapon_ 로 시작)을 먼저, 나머지 소켓을 뒤에 둔다.
	UFUNCTION()
	static TArray<FString> GetWeaponSocketNames();
};
