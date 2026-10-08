// Created By Gornage 2026

#include "MetropiaBattleGameState.h"

void AMetropiaBattleGameState::AddPlayerState(APlayerState* PlayerState)
{
	const bool bAlreadyHad = PlayerArray.Contains(PlayerState);
	Super::AddPlayerState(PlayerState);
	
	// 없었으면, 이벤트 바인딩되어있던 함수 브로드캐스트
	if (!bAlreadyHad && OnPlayerStateAdd.IsBound())
	{
		OnPlayerStateAdd.Broadcast(PlayerState);
	}
}

void AMetropiaBattleGameState::RemovePlayerState(APlayerState* PlayerState)
{
	const bool bAlreadyHad = PlayerArray.Contains(PlayerState);
	
	// 있었으면, 이벤트 바인딩되어있던 함수 브로드캐스트
	if (bAlreadyHad && OnPlayerStateRemoved.IsBound())
	{
		OnPlayerStateRemoved.Broadcast(PlayerState);
	}
	
	Super::RemovePlayerState(PlayerState);
}
