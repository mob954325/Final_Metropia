/*
* [261006] 게임 시작 시 해상도를 1920x1080 전체화면으로 강제 적용 (에디터·데디케이티드 서버 제외)
* @date 2026-10-06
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
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "SocketSubsystem.h"
#include "Metropia/UI/Business/Recipe/MetropiaRecipeCreateWidget.h"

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

	// 해상도는 1920x1080 전체화면으로 고정한다. 저장된 유저 설정·커맨드라인 값보다 우선한다.
	// PIE에서는 에디터 창에 영향을 주지 않도록 건너뛴다.
	if (!GIsEditor && !IsRunningDedicatedServer())
	{
		if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
		{
			Settings->SetScreenResolution(FIntPoint(1920, 1080));
			Settings->SetFullscreenMode(EWindowMode::Fullscreen);
			Settings->ApplyResolutionSettings(false);
			Settings->SaveSettings();
		}
	}

	// 1. 맵 로딩 시작(PreLoadMap) 이벤트에 내 함수 연결
	FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UMetropiaGameInstance::BeginLoadingScreen);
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
				// 중요 🌟 : MoviePlayer는 UMG가 아니라 C++ Slate 위젯을 받기 때문에 TakeWidget()으로 변환해 줍니다.
				LoadingScreen.WidgetLoadingScreen = LoadingWidget->TakeWidget();
			}
		}

		// 설정한 속성들을 MoviePlayer에 집어넣고 실행!
		GetMoviePlayer()->SetupLoadingScreen(LoadingScreen);
		GetMoviePlayer()->PlayMovie();
	}
}
