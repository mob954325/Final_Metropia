/**
 * @brief : 유저 정보를 미리 가져오는 기능을 위한 클래스
 * @details :
 *			기능을 확장하려면 서브시스템으로 나누면서 하면 됩니다.
 * @authors : 이창진
 */

#include "MetropiaGameInstance.h"
#include "Interfaces/IHttpResponse.h"
#include "Json.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "SocketSubsystem.h"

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
