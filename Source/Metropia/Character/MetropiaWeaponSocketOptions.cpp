/*
* [261022] 무기 Fragment의 부착 소켓 드롭다운 목록 (KAN-1031)
* @date 2026-10-22
*/

#include "MetropiaWeaponSocketOptions.h"

#include "Animation/Skeleton.h"
#include "Engine/SkeletalMeshSocket.h"

TArray<FString> UMetropiaWeaponSocketOptions::GetWeaponSocketNames()
{
	TArray<FString> WeaponSockets;
	TArray<FString> OtherSockets;
	const USkeleton* Skeleton = LoadObject<USkeleton>(nullptr, TEXT("/Game/Assets/Characters/Byori/Byori_Skeleton.Byori_Skeleton"));
	if (Skeleton)
	{
		for (const USkeletalMeshSocket* Socket : Skeleton->Sockets)
		{
			if (!Socket)
			{
				continue;
			}
			const FString Name = Socket->SocketName.ToString();
			(Name.StartsWith(TEXT("Weapon_")) ? WeaponSockets : OtherSockets).Add(Name);
		}
	}
	WeaponSockets.Sort();
	OtherSockets.Sort();
	WeaponSockets.Append(OtherSockets);
	return WeaponSockets;
}
