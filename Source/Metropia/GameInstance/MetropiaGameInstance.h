/*
* [261103] 로딩 화면 DA, 다음 로딩 상태 이름 지정, 맵 로드 완료 알림 추가
* @date 2026-11-03
*/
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

class UMetropiaLoadingScreenDataAsset;
class UMetropiaLoadingWidget;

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
	
	// 다음 로딩 화면 한 번에 한해 LoadingScreenData.StatusTexts의 이 이름을 사용한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Loading")
	void SetNextLoadingStatusName(FName InStatusName);
	
protected:
	// 로딩 시작 시 실행될 함수
	UFUNCTION(BlueprintCallable)
	void BeginLoadingScreen(const FString& MapName);
	
	// 최소 로딩시간
	float MinLoadingTime = 1.0f;
	
	// 블루프린트에서 우리가 만든 WBP_LoadingScreen을 지정할 변수
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> LoadingWidgetClass;
	
	// 로딩 화면 문구 선택 규칙
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TObjectPtr<UMetropiaLoadingScreenDataAsset> LoadingScreenData;
	
private:
	void EndLoadingScreen(UWorld* LoadedWorld);

	UPROPERTY()
	TObjectPtr<UMetropiaLoadingWidget> ActiveLoadingWidget;

	FName NextLoadingStatusName;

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
