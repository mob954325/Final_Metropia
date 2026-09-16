/**
 * @class : 블루프린트로 만들어 관리하기 위한 플레이어 스테이트 클래스입니다
 * @authors : 이창진
*/


#include "MetropiaPlayerState.h"

#include "Metropia/Character/MetropiaCharacter.h"
#include "Net/UnrealNetwork.h"

void AMetropiaPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMetropiaPlayerState, ReplicatedPlayerName);
	DOREPLIFETIME(AMetropiaPlayerState, ReplicatedIpAddress);
}

void AMetropiaPlayerState::SetReplicatedPlayerInfo(const FString& InPlayerName, const FString& InIpAddress)
{
	const FString SanitizedPlayerName = InPlayerName.TrimStartAndEnd().IsEmpty()
		? TEXT("UnknownDevice")
		: InPlayerName.TrimStartAndEnd();

	const FString SanitizedIpAddress = InIpAddress.TrimStartAndEnd().IsEmpty()
		? TEXT("Unavailable")
		: InIpAddress.TrimStartAndEnd();

	ReplicatedPlayerName = SanitizedPlayerName;
	SetPlayerName(SanitizedPlayerName);
	ReplicatedIpAddress = SanitizedIpAddress;
	NotifyPawnPlayerInfoUpdated();
	ForceNetUpdate();
}

FText AMetropiaPlayerState::GetReplicatedPlayerNameText() const
{
	const FString& PlayerName = ReplicatedPlayerName.IsEmpty() ? GetPlayerName() : ReplicatedPlayerName;
	return FText::FromString(PlayerName.IsEmpty() ? TEXT("UnknownDevice") : PlayerName);
}

FText AMetropiaPlayerState::GetReplicatedIpAddressText() const
{
	return FText::FromString(ReplicatedIpAddress.IsEmpty() ? TEXT("Unavailable") : ReplicatedIpAddress);
}

FString AMetropiaPlayerState::GetReplicatedIpAddress() const
{
	return ReplicatedIpAddress;
}

void AMetropiaPlayerState::OnRep_ReplicatedPlayerName()
{
	SetPlayerName(ReplicatedPlayerName.IsEmpty() ? TEXT("UnknownDevice") : ReplicatedPlayerName);
	NotifyPawnPlayerInfoUpdated();
}

void AMetropiaPlayerState::OnRep_ReplicatedIpAddress()
{
	NotifyPawnPlayerInfoUpdated();
}

void AMetropiaPlayerState::NotifyPawnPlayerInfoUpdated() const
{
	if (AMetropiaCharacter* MetropiaCharacter = Cast<AMetropiaCharacter>(GetPawn()))
	{
		MetropiaCharacter->RequestNameTagRefresh();
	}
}
