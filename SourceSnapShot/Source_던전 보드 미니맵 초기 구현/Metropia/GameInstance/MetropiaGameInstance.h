/**
 * @class : 유저 정보를 미리 가져오는 기능을 위한 클래스
 * @details :
 *			기능을 확장하려면 서브시스템으로 나누면서 하면 됩니다.
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Http.h"
#include "MetropiaGameInstance.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMetropiaMatchmakingResult, bool, bSuccess, const FString&, Message);

UCLASS(Config=Game)
class METROPIA_API UMetropiaGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	UFUNCTION(BlueprintPure)
	FText GetLocalMachineNameText() const;

	UFUNCTION(BlueprintPure)
	FText GetLocalIpAddressText() const;

	UFUNCTION(BlueprintPure)
	FText GetLocalUserNameText() const;

	UFUNCTION(BlueprintCallable)
	void RefreshLocalUserInfo();

	UFUNCTION(BlueprintCallable, Category="Metropia|Matching")
	void SetMatchingServerBaseUrl(const FString& InBaseUrl);

	UFUNCTION(BlueprintPure, Category="Metropia|Matching")
	FString GetMatchingServerBaseUrl() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Matching")
	FString GetLastAssignedServerAddress() const;

	UFUNCTION(BlueprintCallable, Category="Metropia|Matching")
	void RequestMatchAndTravel(const FString& PlayerId, const FString& PlayerName, const FString& BuildVersion);

	UFUNCTION(BlueprintCallable, Category="Metropia|Matching")
	void TravelToDedicatedServerAddress(const FString& ServerAddress);

	UPROPERTY(BlueprintAssignable, Category="Metropia|Matching")
	FMetropiaMatchmakingResult OnMatchmakingResult;

private:
	void HandleMatchResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful);

	UPROPERTY()
	FText CachedLocalMachineNameText;

	UPROPERTY()
	FText CachedLocalIpAddressText;

	UPROPERTY()
	FText CachedLocalUserNameText;

	UPROPERTY(Config, EditAnywhere, Category="Metropia|Matching")
	FString MatchingServerBaseUrl = TEXT("http://127.0.0.1:18080");

	UPROPERTY()
	FString LastAssignedServerAddress;
};
