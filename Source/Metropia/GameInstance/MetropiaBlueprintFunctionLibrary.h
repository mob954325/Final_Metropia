/**
 * @class : 블루프린트에서 스태틱으로 함수를 사용하기 위한 클래스
 * @details :
 *			기능을 확장하려면 함수를 추가하면 됩니다. 다만 GI에서의 사용과 각 언리얼 함수의 실행 시점을 잘 알아야합니다. 꼬이면 망함
 * @authors : 이창진, 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "MetropiaBlueprintFunctionLibrary.generated.h"

struct FInv_ItemManifest;
struct FInv_TextFragment;
struct FInv_ImageFragment;
class UMetropiaUpgradeSpatial;
class UMetropiaInventoryControllerComponent;
class UInv_InventoryControllerComponent;
class AMetropiaPlayerController;
class APlayerController;

UCLASS()
class METROPIA_API UMetropiaBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo", meta=(WorldContext="WorldContextObject"))
	static FText GetMetropiaLocalMachineNameText(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo", meta=(WorldContext="WorldContextObject"))
	static FText GetMetropiaLocalUserNameText(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo", meta=(WorldContext="WorldContextObject"))
	static FText GetMetropiaLocalIpAddressText(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo")
	static FText GetMetropiaReplicatedPlayerNameText(const UObject* ContextObject);

	UFUNCTION(BlueprintPure, Category="Metropia|UserInfo")
	static FText GetMetropiaReplicatedIpAddressText(const UObject* ContextObject);
	
	UFUNCTION(BlueprintPure, Category="Metropia|Metropia")
	static AMetropiaCharacter* GetMetropiaCharacter(UObject* ContextObject);

	UFUNCTION(BlueprintPure, Category = "Metropia|Metropia")
	static AMetropiaPlayerController* GetMetropiaPlayerController(UObject* WorldContextObject);
	
	UFUNCTION(BlueprintPure, Category = "Metropia|Inventory")
	static UMetropiaInventoryControllerComponent* GetInventoryControllerComponent(UObject* ContextObject);

	UFUNCTION(BlueprintPure, Category = "Metropia|Player")
	static APlayerController* GetOwningPlayerControllerFromContext(UObject* ContextObject);
	
	UFUNCTION(BlueprintPure, Category = "Metropia|Widget")
	static UBattleMainWidget* GetBattleMainWidget(UObject* ContextObject);
	
	// HUD에서 BattleMainWidget -> MetropiaInventorySpatialWidget -> MetropiaUpgradeSpatial 검색
	UFUNCTION(BlueprintPure, Category = "Metropia|Widget")
	static UMetropiaUpgradeSpatial* GetMetropiaUpgradeSpatial(UObject* ContextObject);
	
	// 로컬플레이어의 렌더텍스쳐 Get함수
	UFUNCTION(BlueprintPure, Category = "Metropia|Minimap")
	static UTextureRenderTarget2D* GetLocalRenderTexture(UObject* ContextObject, bool& CheckOut);
	
	// 로컬플레이어의 씬캡쳐 Get함수
	UFUNCTION(BlueprintPure, Category = "Metropia|Minimap")
	static USceneCaptureComponent2D* GetSceneCaptureComponent2D(UObject* ContextObject, bool& CheckOut);
	
	// 화면에 PrintString해주는 헬퍼함수
	UFUNCTION(BlueprintCallable, Category = "Metropia|Helper")
	static void PrintStringWithClass(const UObject* CallerObject, const FString& Message);
	
	// 화면에 대화창 띄우는 함수
	UFUNCTION(BlueprintCallable, Category = "Metropia|Helper")
	static bool PlayConversation(FName SceneId, APlayerController* PC = nullptr);
	
	
	/**
	 *	@brief		아이템 프레그먼트 관련 함수들 
	 *	@author		이창진
	 */
	
	// ------------------------------------------------------------------------
	// Item Catalog / Inventory Helper
	// ------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category="Metropia|Inventory|Catalog")
	static UTexture2D* LoadCatalogIconFromDirectory(FName IconId, const FString& DirectoryPath);

	UFUNCTION(BlueprintCallable, Category="Metropia|Inventory|Catalog")
	static UTexture2D* LoadCatalogIconFromIconId(FName IconId);

	UFUNCTION(BlueprintPure, Category="Metropia|Inventory|Catalog")
	static FText MakeTypeText(const FInv_ItemManifest& Manifest);

	UFUNCTION(BlueprintPure, Category="Metropia|Inventory|Catalog")
	static FText MakeEffectText(const FInv_ItemManifest& Manifest);

	UFUNCTION(BlueprintPure, Category="Metropia|Inventory|Catalog")
	static FText MakeDescriptionText(const FInv_ItemManifest& Manifest, const FText& FallbackDescription);

	UFUNCTION(BlueprintPure, Category="Metropia|Inventory|Catalog")
	static FText MakeCatalogTypeText(const FInv_ItemCatalogRow& ItemRow);

	UFUNCTION(BlueprintPure, Category="Metropia|Inventory|Catalog")
	static FText MakeCatalogEffectText(const FInv_ItemCatalogRow& ItemRow);

	UFUNCTION(BlueprintPure, Category="Metropia|Inventory|Catalog")
	static UTexture2D* FindCatalogIconFromActorClass(TSubclassOf<AActor> ActorClass);
	
	static const FInv_TextFragment* FindTextFragmentByTagOrNull(
		const FInv_ItemManifest& Manifest,
		const FGameplayTag& FragmentTag
	);

	static const FInv_ImageFragment* FindIconFragmentOrNull(const FInv_ItemManifest& Manifest);
	
	UFUNCTION(BlueprintCallable, Category="Metropia|Inventory|Component")
	static UInv_InventoryComponent* GetPlayerInventoryComponent(const UUserWidget* Widget);
};
