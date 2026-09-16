/*
* [260729] PlayConversation 구현. HUD의 WidgetOverlay를 UBaseWidget으로 캐스팅해 대화를 재생한다
* @date 2026-07-29
*/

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
#include "Kismet/GameplayStatics.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Player/Inv_InventoryControllerComponent.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/Components/Character/MetropiaWorldMinimapComponent.h"
#include "Metropia/UI/Battle/BattleMainWidget.h"
#include "Metropia/UI/Battle/Inventory/MetropiaInventorySpatialWidget.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"
#include "Metropia/UI/Overlay/BaseWidget.h"
#include "Engine/Engine.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Niagara/MetropiaNiagaraSubsystem.h"
#include "Upgrade/Inv_ItemCatalogTypes.h"

/**
 * @brief		여기서 사용하는 Manifest 관련 함수 모음입니다.
 * @author		이창진
 * @details		Fragment를 사용하기 위해서 정의합니다.
 */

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

AMetropiaCharacter* UMetropiaBlueprintFunctionLibrary::GetMetropiaCharacter(
	UObject* ContextObject)
{
	if (!IsValid(ContextObject))
	{
		return nullptr;
	}

	if (AMetropiaCharacter* Character = Cast<AMetropiaCharacter>(ContextObject))
	{
		return Character;
	}

	if (UActorComponent* Component = Cast<UActorComponent>(ContextObject))
	{
		return GetMetropiaCharacter(Component->GetOwner());
	}

	if (AMetropiaPlayerController* PC = GetMetropiaPlayerController(ContextObject))
	{
		return PC->GetPawn<AMetropiaCharacter>();
	}

	if (APawn* Pawn = Cast<APawn>(ContextObject))
	{
		return Cast<AMetropiaCharacter>(Pawn);
	}

	if (AActor* Actor = Cast<AActor>(ContextObject))
	{
		if (AMetropiaCharacter* OwnerCharacter = Cast<AMetropiaCharacter>(Actor->GetOwner()))
		{
			return OwnerCharacter;
		}

		if (APawn* InstigatorPawn = Actor->GetInstigator())
		{
			return Cast<AMetropiaCharacter>(InstigatorPawn);
		}
	}

	return nullptr;
}

AMetropiaPlayerController* UMetropiaBlueprintFunctionLibrary::GetMetropiaPlayerController(UObject* ContextObject)
{
	if (!IsValid(ContextObject))
	{
		return nullptr;
	}

	if (AMetropiaPlayerController* PC = Cast<AMetropiaPlayerController>(ContextObject))
	{
		return PC;
	}

	if (const UUserWidget* Widget = Cast<UUserWidget>(ContextObject))
	{
		return Cast<AMetropiaPlayerController>(Widget->GetOwningPlayer());
	}

	if (const UActorComponent* Component = Cast<UActorComponent>(ContextObject))
	{
		return GetMetropiaPlayerController(Component->GetOwner());
	}

	if (const APawn* Pawn = Cast<APawn>(ContextObject))
	{
		return Cast<AMetropiaPlayerController>(Pawn->GetController());
	}

	if (const AActor* Actor = Cast<AActor>(ContextObject))
	{
		if (AMetropiaPlayerController* PC = Cast<AMetropiaPlayerController>(Actor->GetOwner()))
		{
			return PC;
		}

		if (const APawn* OwnerPawn = Cast<APawn>(Actor->GetOwner()))
		{
			return Cast<AMetropiaPlayerController>(OwnerPawn->GetController());
		}

		return Cast<AMetropiaPlayerController>(Actor->GetInstigatorController());
	}

	return nullptr;
}

UMetropiaInventoryControllerComponent* UMetropiaBlueprintFunctionLibrary::GetInventoryControllerComponent(
	UObject* ContextObject)
{
	AMetropiaPlayerController* PC = GetMetropiaPlayerController(ContextObject);
	if (!IsValid(PC))
	{
		return nullptr;
	}

	return PC->FindComponentByClass<UMetropiaInventoryControllerComponent>();
}

APlayerController* UMetropiaBlueprintFunctionLibrary::GetOwningPlayerControllerFromContext(UObject* ContextObject)
{
	if (!IsValid(ContextObject))
	{
		return nullptr;
	}

	if (APlayerController* PlayerController = Cast<APlayerController>(ContextObject))
	{
		return PlayerController;
	}

	if (UActorComponent* ActorComponent = Cast<UActorComponent>(ContextObject))
	{
		AActor* Owner = ActorComponent->GetOwner();

		if (APlayerController* PlayerController = Cast<APlayerController>(Owner))
		{
			return PlayerController;
		}

		if (APawn* Pawn = Cast<APawn>(Owner))
		{
			return Cast<APlayerController>(Pawn->GetController());
		}
	}

	if (APawn* Pawn = Cast<APawn>(ContextObject))
	{
		return Cast<APlayerController>(Pawn->GetController());
	}

	if (UUserWidget* UserWidget = Cast<UUserWidget>(ContextObject))
	{
		return UserWidget->GetOwningPlayer();
	}

	if (AActor* Actor = Cast<AActor>(ContextObject))
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(Actor->GetOwner()))
		{
			return PlayerController;
		}

		if (APawn* OwnerPawn = Cast<APawn>(Actor->GetOwner()))
		{
			return Cast<APlayerController>(OwnerPawn->GetController());
		}
	}

	return nullptr;
}

UBattleMainWidget* UMetropiaBlueprintFunctionLibrary::GetBattleMainWidget(UObject* ContextObject)
{
	AMetropiaPlayerController* PC = GetMetropiaPlayerController(ContextObject);
	if (!IsValid(PC))
	{
		UE_LOG(LogTemp, Warning, TEXT("GetBattleMainWidget : PlayerController is invalid."));
		return nullptr;
	}

	const AMetropiaHUD* MetropiaHUD = Cast<AMetropiaHUD>(PC->GetHUD());
	if (!IsValid(MetropiaHUD) || !IsValid(MetropiaHUD->WidgetOverlay))
	{
		UE_LOG(LogTemp, Warning, TEXT("GetBattleMainWidget : MetropiaHUD is invalid."));
		return nullptr;
	}

	UBattleMainWidget* BattleMainWidget = Cast<UBattleMainWidget>(MetropiaHUD->WidgetOverlay);
	if (!IsValid(BattleMainWidget))
	{
		UE_LOG(LogTemp, Warning, TEXT("GetBattleMainWidget : WidgetOverlay is not BattleMainWidget."));
		return nullptr;
	}

	return BattleMainWidget;
}

// HUD에서 BattleMainWidget -> MetropiaInventorySpatialWidget -> MetropiaUpgradeSpatial 검색
UMetropiaUpgradeSpatial* UMetropiaBlueprintFunctionLibrary::GetMetropiaUpgradeSpatial(UObject* ContextObject)
{
	AMetropiaPlayerController* PC = GetMetropiaPlayerController(ContextObject);
	if (!IsValid(PC))
	{
		return nullptr;
	}
	
	AMetropiaHUD* HUD = Cast<AMetropiaHUD>(PC->GetHUD());
	if (!IsValid(HUD) || !IsValid(HUD->WidgetOverlay))
	{
		return nullptr;
	}
	
	UBattleMainWidget* BattleMainWidget = Cast<UBattleMainWidget>(HUD->WidgetOverlay);
	if (!IsValid(BattleMainWidget))
	{
		return nullptr;
	}
	
	UMetropiaInventorySpatialWidget* MetropiaInventorySpatialWidget = BattleMainWidget->WBP_InventorySpatial.Get();
	if (!IsValid(MetropiaInventorySpatialWidget))
	{
		return nullptr;
	}
	
	UMetropiaUpgradeSpatial* MetropiaUpgradeSpatial = MetropiaInventorySpatialWidget->GetMetropiaUpgradeSpatial();
	if (!MetropiaUpgradeSpatial)
	{
		return nullptr;
	}
	
	return MetropiaUpgradeSpatial;
}

UTextureRenderTarget2D* UMetropiaBlueprintFunctionLibrary::GetLocalRenderTexture(
	UObject* ContextObject, bool& CheckOut)
{
	// Pawn 변환
	if (const AMetropiaCharacter* Character = GetMetropiaCharacter(ContextObject))
	{
		if (auto Component = Character->GetComponentByClass<UMetropiaWorldMinimapComponent>())
		{
			if (Component->RenderTarget2D)
			{
				CheckOut = true;
				return Component->RenderTarget2D;
			}
		}
	}
	
	CheckOut = false;
	return nullptr;
}

USceneCaptureComponent2D* UMetropiaBlueprintFunctionLibrary::GetSceneCaptureComponent2D(UObject* ContextObject, bool& CheckOut)
{
	// Pawn 변환
	if (const AMetropiaCharacter* Character = GetMetropiaCharacter(ContextObject))
	{
		if (auto Component = Character->GetComponentByClass<UMetropiaWorldMinimapComponent>())
		{
			if (Component->SceneCaptureComponent)
			{
				CheckOut = true;
				return Component->SceneCaptureComponent;
			}
		}
	}
	
	CheckOut = false;
	return nullptr;
}

void UMetropiaBlueprintFunctionLibrary::PrintStringWithClass(const UObject* CallerObject, const FString& Message)
{
	if (!IsValid(CallerObject))
		return;
		
	const FString ClassName = IsValid(CallerObject)
		? CallerObject->GetClass()->GetName()
		: TEXT("");

	const FString PrintMessage = FString::Printf(
		TEXT("%s::%s"),
		*ClassName,
		*Message
	);

	if (!ClassName.IsEmpty())
	{
		UKismetSystemLibrary::PrintString(
		CallerObject,
		PrintMessage,
		true,   // bPrintToScreen
		true    // bPrintToLog
		);
	}
}

// 화면에 대화창 띄우는 함수
bool UMetropiaBlueprintFunctionLibrary::PlayConversation(const FName SceneId, APlayerController* PC)
{
	// PC를 넘기지 않았으면 현재 플레이 월드의 0번 플레이어컨트롤러를 쓴다
	if (!IsValid(PC))
	{
		UWorld* PlayWorld = IsValid(GEngine) ? GEngine->GetCurrentPlayWorld() : nullptr;
		if (IsValid(PlayWorld))
		{
			PC = UGameplayStatics::GetPlayerController(PlayWorld, 0);
		}
	}

	if (!IsValid(PC))
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayConversation : PlayerController is invalid."));
		return false;
	}

	const AMetropiaHUD* MetropiaHUD = Cast<AMetropiaHUD>(PC->GetHUD());
	if (!IsValid(MetropiaHUD) || !IsValid(MetropiaHUD->WidgetOverlay))
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayConversation : MetropiaHUD is invalid."));
		return false;
	}

	UBaseWidget* BaseWidget = Cast<UBaseWidget>(MetropiaHUD->WidgetOverlay);
	if (!IsValid(BaseWidget))
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayConversation : WidgetOverlay is not BaseWidget."));
		return false;
	}

	BaseWidget->PlayConversation(SceneId);
	return true;
}


UTexture2D* UMetropiaBlueprintFunctionLibrary::LoadCatalogIconFromDirectory(
	FName IconId,
	const FString& DirectoryPath
)
{
	FString CleanIconName = IconId.ToString().TrimStartAndEnd();
	if (CleanIconName.IsEmpty() || DirectoryPath.IsEmpty())
	{
		return nullptr;
	}

	CleanIconName.ReplaceInline(TEXT("\\"), TEXT("/"));
	CleanIconName.RemoveFromStart(TEXT("/"));

	const FString Extension = FPaths::GetExtension(CleanIconName);
	if (!Extension.IsEmpty())
	{
		CleanIconName.LeftChopInline(Extension.Len() + 1);
	}

	const FString AssetName = FPaths::GetBaseFilename(CleanIconName);
	if (AssetName.IsEmpty())
	{
		return nullptr;
	}

	const FString ObjectPath = FString::Printf(
		TEXT("%s/%s.%s"),
		*DirectoryPath,
		*CleanIconName,
		*AssetName
	);

	return LoadObject<UTexture2D>(nullptr, *ObjectPath);
}

UTexture2D* UMetropiaBlueprintFunctionLibrary::LoadCatalogIconFromIconId(FName IconId)
{
	if (IconId.IsNone())
	{
		return nullptr;
	}

	static const FString IconDirectories[] =
	{
		TEXT("/Game/Assets/UI/Battle"),
		TEXT("/Game/Assets/UI/Business/ItemIcon"),
		TEXT("/Game/Assets/UI/Inventory/ItemIcon")
	};

	for (const FString& IconDirectory : IconDirectories)
	{
		if (UTexture2D* IconTexture = LoadCatalogIconFromDirectory(IconId, IconDirectory))
		{
			return IconTexture;
		}
	}

	return nullptr;
}

const FInv_TextFragment* UMetropiaBlueprintFunctionLibrary::FindTextFragmentByTagOrNull(
	const FInv_ItemManifest& Manifest,
	const FGameplayTag& FragmentTag
)
{
	if (const FInv_TextFragment* Fragment =
		Manifest.GetFragmentOfTypeWithTag<FInv_TextFragment>(FragmentTag))
	{
		return Fragment;
	}

	return nullptr;
}

const FInv_ImageFragment* UMetropiaBlueprintFunctionLibrary::FindIconFragmentOrNull(
	const FInv_ItemManifest& Manifest
)
{
	if (const FInv_ImageFragment* Fragment =
		Manifest.GetFragmentOfTypeWithTag<FInv_ImageFragment>(FragmentTags::IconFragment))
	{
		return Fragment;
	}

	return Manifest.GetFragmentOfType<FInv_ImageFragment>();
}

UInv_InventoryComponent* UMetropiaBlueprintFunctionLibrary::GetPlayerInventoryComponent(const UUserWidget* Widget)
{
	AMetropiaPlayerController* MetropiaPlayerController = GetMetropiaPlayerController(Widget->GetOwningPlayer());
	if (!IsValid(MetropiaPlayerController))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBlueprintFunctionLibrary::GetPlayerInventoryComponent : PlayerController is invalid."));
		return nullptr;
	}
	UInv_InventoryComponent* InventoryComponent = MetropiaPlayerController->GetPlayerInventoryComponent();
	if (!IsValid(InventoryComponent))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMetropiaBlueprintFunctionLibrary::GetPlayerInventoryComponent : InventoryComponent is invalid."));
		return nullptr;
	}
	
	return InventoryComponent;
}

FText UMetropiaBlueprintFunctionLibrary::MakeTypeText(const FInv_ItemManifest& Manifest)
{
	if (const FInv_ItemIdentityFragment* IdentityFragment =
		Manifest.GetFragmentOfType<FInv_ItemIdentityFragment>())
	{
		if (!IdentityFragment->GetDataType().IsNone())
		{
			return FText::FromName(IdentityFragment->GetDataType());
		}
	}

	if (const FInv_TextFragment* TypeFragment =
		FindTextFragmentByTagOrNull(Manifest, FragmentTags::ItemTypeFragment))
	{
		return TypeFragment->GetText();
	}

	const UEnum* CategoryEnum = StaticEnum<EInv_ItemCategory>();
	return IsValid(CategoryEnum)
		? CategoryEnum->GetDisplayNameTextByValue(static_cast<int64>(Manifest.GetItemCategory()))
		: FText::FromString(TEXT("타입"));
}

FText UMetropiaBlueprintFunctionLibrary::MakeEffectText(const FInv_ItemManifest& Manifest)
{
	if (const FInv_TextFragment* PrimaryTextFragment =
		FindTextFragmentByTagOrNull(Manifest, FragmentTags::PrimaryStatFragment))
	{
		return PrimaryTextFragment->GetText();
	}

	if (const FInv_LabeledNumberFragment* PrimaryStatFragment =
		Manifest.GetFragmentOfTypeWithTag<FInv_LabeledNumberFragment>(FragmentTags::PrimaryStatFragment))
	{
		return FText::Format(
			FText::FromString(TEXT("효과 : {0}")),
			FText::AsNumber(PrimaryStatFragment->GetValue())
		);
	}

	if (const FInv_ItemIdentityFragment* IdentityFragment =
		Manifest.GetFragmentOfType<FInv_ItemIdentityFragment>())
	{
		if (IdentityFragment->GetTier() > 0)
		{
			return FText::Format(
				FText::FromString(TEXT("티어 : {0}")),
				FText::AsNumber(IdentityFragment->GetTier())
			);
		}
	}

	return FText::FromString(TEXT("Effect"));
}

FText UMetropiaBlueprintFunctionLibrary::MakeDescriptionText(
	const FInv_ItemManifest& Manifest,
	const FText& FallbackDescription
)
{
	if (const FInv_TextFragment* FlavorTextFragment =
		FindTextFragmentByTagOrNull(Manifest, FragmentTags::FlavorTextFragment))
	{
		return FlavorTextFragment->GetText();
	}

	return FallbackDescription.IsEmpty()
		? FText::FromString(TEXT("아이템 내용"))
		: FallbackDescription;
}

FText UMetropiaBlueprintFunctionLibrary::MakeCatalogTypeText(const FInv_ItemCatalogRow& ItemRow)
{
	if (!ItemRow.TypeText.IsEmpty())
	{
		return ItemRow.TypeText;
	}

	if (!ItemRow.ItemType.IsNone())
	{
		return FText::FromName(ItemRow.ItemType);
	}

	if (!ItemRow.DataType.IsNone())
	{
		return FText::FromName(ItemRow.DataType);
	}

	return FText::FromString(TEXT("타입"));
}

FText UMetropiaBlueprintFunctionLibrary::MakeCatalogEffectText(const FInv_ItemCatalogRow& ItemRow)
{
	if (ItemRow.Tier > 0)
	{
		return FText::Format(
			FText::FromString(TEXT("티어 : {0}")),
			FText::AsNumber(ItemRow.Tier)
		);
	}

	if (ItemRow.AttackPower > 0.0f || ItemRow.AmmoSize > 0 || ItemRow.AttackSpeed > 0.0f)
	{
		return FText::Format(
			FText::FromString(TEXT("공격력 {0}, 탄창 {1}, 공격속도 {2}")),
			FText::AsNumber(ItemRow.AttackPower),
			FText::AsNumber(ItemRow.AmmoSize),
			FText::AsNumber(ItemRow.AttackSpeed)
		);
	}

	if (ItemRow.Defense > 0.0f || ItemRow.Hp > 0.0f)
	{
		return FText::Format(
			FText::FromString(TEXT("방어력 {0}, 체력 {1}")),
			FText::AsNumber(ItemRow.Defense),
			FText::AsNumber(ItemRow.Hp)
		);
	}

	if (ItemRow.HealAmount > 0.0f)
	{
		return FText::Format(
			FText::FromString(TEXT("회복량 {0}")),
			FText::AsNumber(ItemRow.HealAmount)
		);
	}

	return FText::FromString(TEXT("Effect"));
}

UTexture2D* UMetropiaBlueprintFunctionLibrary::FindCatalogIconFromActorClass(
	TSubclassOf<AActor> ActorClass
)
{
	if (!ActorClass)
	{
		return nullptr;
	}

	const AMetropiaItemActor* DefaultItemActor =
		Cast<AMetropiaItemActor>(ActorClass->GetDefaultObject());

	if (!IsValid(DefaultItemActor) || !IsValid(DefaultItemActor->GetItemComponent()))
	{
		return nullptr;
	}

	const FInv_ItemManifest Manifest =
		DefaultItemActor->GetItemComponent()->GetItemManifest();

	if (const FInv_ImageFragment* IconFragment = FindIconFragmentOrNull(Manifest))
	{
		return IconFragment->GetIcon();
	}

	return nullptr;
}
