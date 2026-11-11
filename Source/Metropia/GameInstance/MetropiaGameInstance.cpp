/*
* [261110] 로딩 화면 위젯을 커서 매핑 래퍼로 감싸 커서 크기 배율 적용
* @date 2026-11-10
*/
/*
* [261103] 클릭 대기 여부를 DA 전환 규칙별 값으로 판단
* [261103] 레벨 전환별 로딩 문구 구성, 로딩 완료 후 클릭 대기, 맵 로드 완료 시 위젯 전환 알림 추가
* @date 2026-11-03
*/
/**
 * @brief : 유저 정보를 미리 가져오는 기능을 위한 클래스
 * @details :
 *			기능을 확장하려면 서브시스템으로 나누면서 하면 됩니다.
 * @authors : 이창진
 */

#include "MetropiaGameInstance.h"
#include "Interfaces/IHttpResponse.h"
#include "Json.h"
#include "MoviePlayer.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "SocketSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "Metropia/UI/Common/Loading/MetropiaLoadingScreenDataAsset.h"
#include "Metropia/UI/Common/Loading/MetropiaLoadingWidget.h"
#include "Metropia/UI/Common/Loading/SMetropiaLoadingCursorBox.h"
#include "Metropia/UI/MetropiaGameViewportClient.h"

void UMetropiaGameInstance::Init()
{
	Super::Init();
	RefreshLocalUserInfo();

	FString ConfigBaseUrl;
	if (GConfig && GConfig->GetString(TEXT("/Script/Metropia.MetropiaGameInstance"), TEXT("MatchingServerBaseUrl"), ConfigBaseUrl, GGameIni) && !ConfigBaseUrl.IsEmpty())
	{
		MatchingServerBaseUrl = ConfigBaseUrl;
	}

	FString CommandLineBaseUrl;
	if (FParse::Value(FCommandLine::Get(), TEXT("MatchServerUrl="), CommandLineBaseUrl) && !CommandLineBaseUrl.IsEmpty())
	{
		MatchingServerBaseUrl = CommandLineBaseUrl;
	}
	
	// 1. 맵 로딩 시작(PreLoadMap) 이벤트에 내 함수 연결
	FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UMetropiaGameInstance::BeginLoadingScreen);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UMetropiaGameInstance::EndLoadingScreen);
}

void UMetropiaGameInstance::SetNextLoadingStatusName(FName InStatusName)
{
	NextLoadingStatusName = InStatusName;
}

void UMetropiaGameInstance::EndLoadingScreen(UWorld* LoadedWorld)
{
	// 위젯 구성 변경은 MoviePlayer가 게임 스레드로 돌아온 뒤 위젯 틱에서 한다.
	if (ActiveLoadingWidget)
	{
		ActiveLoadingWidget->NotifyLoadingFinished();
		ActiveLoadingWidget = nullptr;
	}
}

void UMetropiaGameInstance::RefreshLocalUserInfo()
{
	CachedLocalMachineNameText = FText::FromString(FPlatformProcess::ComputerName());
	CachedLocalUserNameText = FText::FromString(FPlatformProcess::UserName(false));

	ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	if (!SocketSubsystem)
	{
		CachedLocalIpAddressText = FText::FromString(TEXT("Unavailable"));
		return;
	}

	bool bCanBindAll = false;
	TSharedRef<FInternetAddr> LocalHostAddress = SocketSubsystem->GetLocalHostAddr(*GLog, bCanBindAll);
	if (!LocalHostAddress->IsValid())
	{
		CachedLocalIpAddressText = FText::FromString(TEXT("Unavailable"));
		return;
	}

	CachedLocalIpAddressText = FText::FromString(LocalHostAddress->ToString(false));
}

FText UMetropiaGameInstance::GetLocalMachineNameText() const
{
	return CachedLocalMachineNameText;
}

FText UMetropiaGameInstance::GetLocalIpAddressText() const
{
	return CachedLocalIpAddressText;
}

FText UMetropiaGameInstance::GetLocalUserNameText() const
{
	return CachedLocalUserNameText;
}

void UMetropiaGameInstance::SetMatchingServerBaseUrl(const FString& InBaseUrl)
{
	MatchingServerBaseUrl = InBaseUrl;
	MatchingServerBaseUrl.TrimStartAndEndInline();
	MatchingServerBaseUrl.RemoveFromEnd(TEXT("/"));
}

FString UMetropiaGameInstance::GetMatchingServerBaseUrl() const
{
	return MatchingServerBaseUrl;
}

FString UMetropiaGameInstance::GetLastAssignedServerAddress() const
{
	return LastAssignedServerAddress;
}

void UMetropiaGameInstance::RequestMatchAndTravel(const FString& PlayerId, const FString& PlayerName, const FString& BuildVersion)
{
	FString BaseUrl = MatchingServerBaseUrl;
	BaseUrl.TrimStartAndEndInline();
	BaseUrl.RemoveFromEnd(TEXT("/"));

	if (BaseUrl.IsEmpty())
	{
		OnMatchmakingResult.Broadcast(false, TEXT("Matching server URL is empty."));
		return;
	}

	TSharedPtr<FJsonObject> Payload = MakeShared<FJsonObject>();
	if (!PlayerId.IsEmpty())
	{
		Payload->SetStringField(TEXT("playerId"), PlayerId);
	}
	Payload->SetStringField(TEXT("playerName"), PlayerName.IsEmpty() ? FPlatformProcess::UserName(false) : PlayerName);
	Payload->SetStringField(TEXT("buildVersion"), BuildVersion.IsEmpty() ? TEXT("dev") : BuildVersion);

	FString RequestBody;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&RequestBody);
	FJsonSerializer::Serialize(Payload.ToSharedRef(), Writer);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(FString::Printf(TEXT("%s/api/match/join"), *BaseUrl));
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetContentAsString(RequestBody);
	Request->OnProcessRequestComplete().BindUObject(this, &UMetropiaGameInstance::HandleMatchResponse);
	if (!Request->ProcessRequest())
	{
		OnMatchmakingResult.Broadcast(false, TEXT("Could not start matchmaking request."));
	}
}

void UMetropiaGameInstance::HandleMatchResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
{
	if (!bWasSuccessful || !Response.IsValid())
	{
		OnMatchmakingResult.Broadcast(false, TEXT("Matchmaking request failed."));
		return;
	}

	const int32 ResponseCode = Response->GetResponseCode();
	const FString ResponseText = Response->GetContentAsString();
	if (ResponseCode < 200 || ResponseCode >= 300)
	{
		OnMatchmakingResult.Broadcast(false, ResponseText);
		return;
	}

	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OnMatchmakingResult.Broadcast(false, TEXT("Invalid matchmaking response."));
		return;
	}

	bool bOk = false;
	if (!Root->TryGetBoolField(TEXT("ok"), bOk) || !bOk)
	{
		FString Message;
		if (!Root->TryGetStringField(TEXT("message"), Message))
		{
			Root->TryGetStringField(TEXT("code"), Message);
		}
		OnMatchmakingResult.Broadcast(false, Message.IsEmpty() ? TEXT("No ready dedicated server.") : Message);
		return;
	}

	const TSharedPtr<FJsonObject>* ServerObject = nullptr;
	if (!Root->TryGetObjectField(TEXT("server"), ServerObject) || !ServerObject || !ServerObject->IsValid())
	{
		OnMatchmakingResult.Broadcast(false, TEXT("Matchmaking response has no server object."));
		return;
	}

	FString ServerAddress;
	if (!(*ServerObject)->TryGetStringField(TEXT("travelUrl"), ServerAddress))
	{
		(*ServerObject)->TryGetStringField(TEXT("address"), ServerAddress);
	}

	if (ServerAddress.IsEmpty())
	{
		OnMatchmakingResult.Broadcast(false, TEXT("Matchmaking response has no server address."));
		return;
	}

	TravelToDedicatedServerAddress(ServerAddress);
	OnMatchmakingResult.Broadcast(true, ServerAddress);
}

void UMetropiaGameInstance::TravelToDedicatedServerAddress(const FString& ServerAddress)
{
	LastAssignedServerAddress = ServerAddress;

	APlayerController* PlayerController = GetFirstLocalPlayerController();
	if (!PlayerController)
	{
		OnMatchmakingResult.Broadcast(false, TEXT("Local player controller is missing."));
		return;
	}

	PlayerController->ClientTravel(ServerAddress, TRAVEL_Absolute);
}

void UMetropiaGameInstance::BeginLoadingScreen(const FString& MapName)
{
	// 데디케이티드 서버에서는 UI를 띄울 필요가 없으므로 방어 코드 작성
	if (!IsRunningDedicatedServer())
	{
		// 로딩 화면 설정 구조체 생성
		FLoadingScreenAttributes LoadingScreen;
        
		// 로딩이 완료되면 알아서 로딩 화면을 지우도록 설정 (매우 편리함!)
		LoadingScreen.bAutoCompleteWhenLoadingCompletes = true;
        
		// 사용자가 클릭하거나 아무 키나 누르면 로딩 화면을 스킵할 수 있게 할지 여부
		LoadingScreen.bWaitForManualStop = false; 
		
		// 최소 로딩시간 설정
		LoadingScreen.MinimumLoadingScreenDisplayTime = MinLoadingTime;

		// 블루프린트에서 LoadingWidgetClass를 잘 할당했는지 체크
		if (LoadingWidgetClass)
		{
			// 위젯을 생성합니다. (GameInstance가 주인이 되도록 this를 넣습니다)
			UUserWidget* LoadingWidget = CreateWidget<UUserWidget>(this, LoadingWidgetClass);
            
			if (LoadingWidget)
			{
				// 로딩 스레드가 그리기 전에 게임 스레드에서 문구를 구성하고, 클릭 전까지 로딩 화면을 유지한다.
				if (UMetropiaLoadingWidget* MetropiaLoadingWidget = Cast<UMetropiaLoadingWidget>(LoadingWidget))
				{
					FText TipText;
					FText StatusText;
					FText CompletedStatusText;
					float MinLoadingStateDuration = 0.f;
					bool bWaitForClick = true;
					if (LoadingScreenData)
					{
						const FString FromMapName = GetWorld() ? UWorld::RemovePIEPrefix(GetWorld()->GetMapName()) : FString();
						LoadingScreenData->ResolveLoadingTexts(FromMapName, MapName, NextLoadingStatusName, TipText, StatusText, bWaitForClick);
						CompletedStatusText = LoadingScreenData->CompletedStatusText;
						MinLoadingStateDuration = LoadingScreenData->MinLoadingStateDuration;
					}
					MetropiaLoadingWidget->SetupLoading(TipText, StatusText, CompletedStatusText, MinLoadingStateDuration);
					ActiveLoadingWidget = MetropiaLoadingWidget;

					// 위젯 클릭의 StopMovie로만 끝낸다. MinimumLoadingScreenDisplayTime이 0 이상이면 키 입력 스킵도 막힌다.
					// 일치한 전환 규칙에서 클릭 대기를 끄면 기존처럼 로딩 완료 시 자동으로 닫는다.
					if (bWaitForClick)
					{
						LoadingScreen.bAutoCompleteWhenLoadingCompletes = false;
						LoadingScreen.bWaitForManualStop = true;
					}
				}
				NextLoadingStatusName = NAME_None;

				// 중요 🌟 : MoviePlayer는 UMG가 아니라 C++ Slate 위젯을 받기 때문에 TakeWidget()으로 변환해 줍니다.
				// 로딩 화면은 게임 뷰포트 밖에 표시되므로 게임과 같은 커서 매핑(크기 배율 포함)을 거치도록 감싼다.
				LoadingScreen.WidgetLoadingScreen = SNew(SMetropiaLoadingCursorBox)
					.ViewportClient(Cast<UMetropiaGameViewportClient>(GetGameViewportClient()))
					[
						LoadingWidget->TakeWidget()
					];
			}
		}

		// 설정한 속성들을 MoviePlayer에 집어넣고 실행!
		GetMoviePlayer()->SetupLoadingScreen(LoadingScreen);
		GetMoviePlayer()->PlayMovie();
	}
}
