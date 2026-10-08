/**
 * @class : 블루프린트에서 스태틱으로 함수를 사용하기 위한 클래스
 * @details :
 *			기능을 확장하려면 함수를 추가하면 됩니다. 다만 GI에서의 사용과 각 언리얼 함수의 실행 시점을 잘 알아야합니다. 꼬이면 망함
 * @authors : 이창진
 */

#include "MetropiaBlueprintFunctionLibrary.h"

#include "MetropiaGameInstance.h"
#include "Metropia/Player/MetropiaPlayerState.h"
#include "Blueprint/UserWidget.h"
#include "Components/ActorComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace MetropiaBlueprintFunctionLibrary
{
	const UMetropiaGameInstance* ResolveMetropiaGameInstance(const UObject* WorldContextObject)
	{
		if (!WorldContextObject)
		{
			return nullptr;
		}

		if (const UWorld* World = WorldContextObject->GetWorld())
		{
			return Cast<UMetropiaGameInstance>(World->GetGameInstance());
		}

		return nullptr;
	}

	bool IsWorldWidgetContext(const UObject* ContextObject)
	{
		if (const UUserWidget* UserWidget = Cast<UUserWidget>(ContextObject))
		{
			return UserWidget->GetTypedOuter<UWidgetComponent>() != nullptr;
		}

		return false;
	}

	const APlayerState* ResolvePlayerStateFromActor(const AActor* Actor)
	{
		if (!Actor)
		{
			return nullptr;
		}

		if (const APlayerState* PlayerState = Cast<APlayerState>(Actor))
		{
			return PlayerState;
		}

		if (const APawn* Pawn = Cast<APawn>(Actor))
		{
			return Pawn->GetPlayerState();
		}

		if (const AController* Controller = Cast<AController>(Actor))
		{
			return Controller->PlayerState;
		}

		return nullptr;
	}

	const APlayerState* ResolvePlayerStateFromObject(const UObject* ContextObject)
	{
		if (!ContextObject)
		{
			return nullptr;
		}

		if (const APlayerState* PlayerState = Cast<APlayerState>(ContextObject))
		{
			return PlayerState;
		}

		if (const AActor* Actor = Cast<AActor>(ContextObject))
		{
			return ResolvePlayerStateFromActor(Actor);
		}

		if (const UActorComponent* ActorComponent = Cast<UActorComponent>(ContextObject))
		{
			return ResolvePlayerStateFromActor(ActorComponent->GetOwner());
		}

		if (const UUserWidget* UserWidget = Cast<UUserWidget>(ContextObject))
		{
			if (const UWidgetComponent* WidgetComponent = UserWidget->GetTypedOuter<UWidgetComponent>())
			{
				if (const APlayerState* PlayerState = ResolvePlayerStateFromActor(WidgetComponent->GetOwner()))
				{
					return PlayerState;
				}
			}

			if (const APlayerController* OwningPlayer = UserWidget->GetOwningPlayer())
			{
				if (OwningPlayer->PlayerState)
				{
					return OwningPlayer->PlayerState;
				}
			}
		}

		return nullptr;
	}
}

FText UMetropiaBlueprintFunctionLibrary::GetMetropiaLocalMachineNameText(const UObject* WorldContextObject)
{
	/**
	 * @brief : 기존 월드 스페이스 위젯 바인딩은 로컬 클라이언트의 GI 캐시 대신, 복제된 액터 정보를 읽도록 유지하세요.
	 */
	if (MetropiaBlueprintFunctionLibrary::IsWorldWidgetContext(WorldContextObject))
	{
		if (const APlayerState* PlayerState = MetropiaBlueprintFunctionLibrary::ResolvePlayerStateFromObject(WorldContextObject))
		{
			const FString PlayerName = PlayerState->GetPlayerName();
			return FText::FromString(PlayerName.IsEmpty() ? TEXT("Unavailable") : PlayerName);
		}

		return FText::FromString(TEXT("Unavailable"));
	}

	if (const UMetropiaGameInstance* MetropiaGI = MetropiaBlueprintFunctionLibrary::ResolveMetropiaGameInstance(WorldContextObject))
	{
		return MetropiaGI->GetLocalMachineNameText();
	}

	return FText::FromString(TEXT("Unavailable"));
}

FText UMetropiaBlueprintFunctionLibrary::GetMetropiaLocalUserNameText(const UObject* WorldContextObject)
{
	if (MetropiaBlueprintFunctionLibrary::IsWorldWidgetContext(WorldContextObject))
	{
		if (const APlayerState* PlayerState = MetropiaBlueprintFunctionLibrary::ResolvePlayerStateFromObject(WorldContextObject))
		{
			const FString PlayerName = PlayerState->GetPlayerName();
			return FText::FromString(PlayerName.IsEmpty() ? TEXT("Unavailable") : PlayerName);
		}

		return FText::FromString(TEXT("Unavailable"));
	}

	if (const UMetropiaGameInstance* MetropiaGI = MetropiaBlueprintFunctionLibrary::ResolveMetropiaGameInstance(WorldContextObject))
	{
		return MetropiaGI->GetLocalUserNameText();
	}

	return FText::FromString(TEXT("Unavailable"));
}

FText UMetropiaBlueprintFunctionLibrary::GetMetropiaLocalIpAddressText(const UObject* WorldContextObject)
{
	if (MetropiaBlueprintFunctionLibrary::IsWorldWidgetContext(WorldContextObject))
	{
		if (const AMetropiaPlayerState* MetropiaPlayerState = Cast<AMetropiaPlayerState>(MetropiaBlueprintFunctionLibrary::ResolvePlayerStateFromObject(WorldContextObject)))
		{
			return MetropiaPlayerState->GetReplicatedIpAddressText();
		}

		return FText::FromString(TEXT("Unavailable"));
	}

	if (const UMetropiaGameInstance* MetropiaGI = MetropiaBlueprintFunctionLibrary::ResolveMetropiaGameInstance(WorldContextObject))
	{
		return MetropiaGI->GetLocalIpAddressText();
	}

	return FText::FromString(TEXT("Unavailable"));
}

FText UMetropiaBlueprintFunctionLibrary::GetMetropiaReplicatedPlayerNameText(const UObject* ContextObject)
{
	if (const AMetropiaPlayerState* MetropiaPlayerState = Cast<AMetropiaPlayerState>(MetropiaBlueprintFunctionLibrary::ResolvePlayerStateFromObject(ContextObject)))
	{
		return MetropiaPlayerState->GetReplicatedPlayerNameText();
	}

	if (const APlayerState* PlayerState = MetropiaBlueprintFunctionLibrary::ResolvePlayerStateFromObject(ContextObject))
	{
		const FString PlayerName = PlayerState->GetPlayerName();
		return FText::FromString(PlayerName.IsEmpty() ? TEXT("Unavailable") : PlayerName);
	}

	return FText::FromString(TEXT("Unavailable"));
}

FText UMetropiaBlueprintFunctionLibrary::GetMetropiaReplicatedIpAddressText(const UObject* ContextObject)
{
	if (const AMetropiaPlayerState* MetropiaPlayerState = Cast<AMetropiaPlayerState>(MetropiaBlueprintFunctionLibrary::ResolvePlayerStateFromObject(ContextObject)))
	{
		return MetropiaPlayerState->GetReplicatedIpAddressText();
	}

	return FText::FromString(TEXT("Unavailable"));
}
