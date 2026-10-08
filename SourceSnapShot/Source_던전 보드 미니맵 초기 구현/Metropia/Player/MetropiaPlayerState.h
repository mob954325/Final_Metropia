/**
 * @class : 블루프린트로 만들어 관리하기 위한 플레이어 스테이트 클래스입니다
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MetropiaPlayerState.generated.h"

UCLASS()
class METROPIA_API AMetropiaPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetReplicatedPlayerInfo(const FString& InPlayerName, const FString& InIpAddress);

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo")
	FText GetReplicatedPlayerNameText() const;

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo")
	FText GetReplicatedIpAddressText() const;

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo")
	FString GetReplicatedIpAddress() const;

private:
	UFUNCTION()
	void OnRep_ReplicatedPlayerName();

	UFUNCTION()
	void OnRep_ReplicatedIpAddress();

	void NotifyPawnPlayerInfoUpdated() const;

	UPROPERTY(ReplicatedUsing=OnRep_ReplicatedPlayerName)
	FString ReplicatedPlayerName;

	UPROPERTY(ReplicatedUsing=OnRep_ReplicatedIpAddress)
	FString ReplicatedIpAddress;
	
	
};
