/*
* [261105] Slate 틱에서 커서 전환을 감지해 재조회하고 전투 복귀 시 포커스 복원
* [261105] 크로스헤어 인스턴스 소유 및 소프트웨어 커서 등록으로 전환
* [261105] 던전 전투와 UI 상태에 따른 크로스헤어 커서 표시 판정 추가
* @date 2026-11-05
* [261102] Cinematic 입력 상태와 SetCinematicInputLocked 추가
* @date 2026-11-02
* [261008] Nakama 로그인·UID 등록 기능 제거
* @date 2026-10-08
* [260929] 사망 연출 컴포넌트 타입을 CombatDeathEffectController로 변경
* @date 2026-09-29
* [260929] 사망 연출 CombatSystemController 기본 컴포넌트 참조 추가
* @date 2026-09-29
* [260921] 시스템·전투 위젯 컨트롤러 컴포넌트를 플레이어 컨트롤러에 등록
* [260922] 옵션 위젯 컨트롤러 컴포넌트 등록
* @date 2026-09-21
* @date 2026-09-22
*/

/**
 * @class : 블루프린트로 만들어 관리하기 위한 플레이어 컨트롤러 클래스입니다
 * @authors : 이창진
*/
// @Update_260511_Gorange : 월드 미니맵 플레이어목록 업데이트 내용 추가

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Metropia/MetropiaComponentAccessors.h"
#include "Metropia/Components/Inventory/MetropiaInventoryControllerComponent.h"
#include "Metropia/Components/UI/Common/MetropiaOptionWidgetController.h"
#include "Metropia/Components/UI/Common/MetropiaSystemWidgetController.h"
#include "MetropiaPlayerController.generated.h"

class UMetropiaInteractionWidgetController;
class UMetropiaInputConfig;
class UInv_InventoryItem;
struct FGameplayTag;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class UMetropiaAbilityInputComponent;
class UMetropiaBattleBoardInputComponent;
class UMetropiaCheatControllerComponent;
class UMetropiaReloadWidgetController;
class UMetropiaCombatSystemWidgetController;
class UCombatDeathEffectController;
class UMetropiaCrosshairWidget;

UENUM(BlueprintType)
enum class EMetropiaPlayerControllerState : uint8
{
	ECombat UMETA(DisplayName="Combat"),
	EInventory UMETA(DisplayName="Inventory"),
	EBoard UMETA(DisplayName="Board"),
	ECinematic UMETA(DisplayName="Cinematic")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLocalPlayerStateReadySignature, APlayerState*, PlayerState, AGameStateBase*, GameStateBase);

UCLASS()
class METROPIA_API AMetropiaPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual EMouseCursor::Type GetMouseCursor() const override;
	bool IsBattleCrosshairCursorActive() const;

	UFUNCTION(BlueprintPure, Category="UI|Crosshair")
	UMetropiaCrosshairWidget* GetBattleCrosshairCursor() const { return BattleCrosshairCursor; }

	UPROPERTY(BlueprintAssignable)
	FOnLocalPlayerStateReadySignature OnLocalPlayerStateReady;

	UFUNCTION(Server, Reliable, BlueprintCallable)
	void OnServerReady();

	UFUNCTION(BlueprintCallable)
	void ChangePlayerControllerState(const EMetropiaPlayerControllerState& NewState);

	UFUNCTION(BlueprintCallable)
	void ChangePlayerControllerIMC(const EMetropiaPlayerControllerState& NewState);

	// 시작 연출처럼 시퀀스가 폰을 움직이는 동안 전투 입력과 이동·시점 입력을 막고, 끝나면 되돌린다.
	UFUNCTION(BlueprintCallable)
	void SetCinematicInputLocked(bool bLocked);

	UFUNCTION(BlueprintPure)
	bool IsCinematicInputLocked() const { return bCinematicInputLocked; }

	UFUNCTION(BlueprintCallable)
	void SetInventoryToggleLocked(const bool& state);

	UFUNCTION(BlueprintCallable)
	bool GetInventoryToggleLocked();

	UFUNCTION(BlueprintCallable)
	void SetBattleBoardToggleLocked(const bool& state);

	UFUNCTION(BlueprintCallable)
	bool GetBattleBoardToggleLocked();

	UFUNCTION(Client, Reliable)
	void ClientPlayNodemapMoveSound();

	UFUNCTION(Client, Reliable)
	void ClientPlaySFX(FName SoundId);

protected:
	AMetropiaPlayerController();

	// 초기화
	virtual void PostInitializeComponents() override;
	
	//인풋 제어 및 마우스 제어
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnRep_PlayerState() override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Data")
	TObjectPtr<UDataTable> ItemCatalog;
	
private:
	bool IsDungeonWorld() const;
	void InitializeBattleCrosshairCursor();
	void RefreshBattleCursorOnSlateTick(float DeltaTime);
	FDelegateHandle BattleCursorSlateTickHandle;
	TOptional<EMouseCursor::Type> LastQueriedBattleCursor;

	UPROPERTY(EditDefaultsOnly, Category="UI|Crosshair")
	TSubclassOf<UMetropiaCrosshairWidget> BattleCrosshairCursorClass;

	UPROPERTY(Transient)
	TObjectPtr<UMetropiaCrosshairWidget> BattleCrosshairCursor;

	// Pressed, Held, Released를 미리 바인딩 해놓고 코드를 짜기
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> CombatInputContext;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> InventoryInputContext;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> BattleBoardInputContext;

	// 움직임은 Axis2D (Vector2D)니까 한번에 다 바인딩은 어려우니 따로 구현
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> MoveAction;

	void Move(const FInputActionValue& InputActionValue);

	// 인풋을 추가할때는 이 밑의 세개의 함수에 액터컴포넌트 함수를 추가하면 됩니다.
	void InputTagPressed(FGameplayTag InputTag);
	void InputTagReleased(FGameplayTag InputTag);
	void InputTagHeld(FGameplayTag InputTag);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input", meta=(AllowPrivateAccess="true"))
	EMetropiaPlayerControllerState InputState = EMetropiaPlayerControllerState::ECombat;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UMetropiaInputConfig> CombatInputConfig;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UMetropiaInputConfig> InventoryInputConfig;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UMetropiaInputConfig> BattleBoardInputConfig;

	bool bCinematicInputLocked = false;
	bool bInventoryToggleLocked = false;
	bool bBattleBoardToggleLocked = false;
	bool bHasSubmittedLocalPlayerInfo = false;
	bool bHasTriedInitialWeaponEquip = false;

	void TrySubmitLocalPlayerInfo();
	void BindInventoryEquipmentEvents();
	void TryEquipInitialWeapon();
	void RefreshEquippedWeaponVisual();
	bool IsVisualWeaponItem(const UInv_InventoryItem* Item) const;

	void GameStateReadyBroadcast();

	UFUNCTION()
	void HandleInventoryItemEquipped(UInv_InventoryItem* EquippedItem);

	UFUNCTION()
	void HandleInventoryItemUnequipped(UInv_InventoryItem* UnequippedItem);

	UFUNCTION(Server, Reliable)
	void ServerSubmitLocalPlayerInfo(const FString& InPlayerName, const FString& InIpAddress);

	UPROPERTY(VisibleAnywhere, Category="Input|Ability")
	TObjectPtr<UMetropiaAbilityInputComponent> AbilityInputComponent;

	UPROPERTY(VisibleAnywhere, Category="Input|BattleBoard")
	TObjectPtr<UMetropiaBattleBoardInputComponent> BattleBoardInputComponent;

	UPROPERTY(EditDefaultsOnly, Category="UI|System")
	TObjectPtr<UMetropiaSystemWidgetController> MetropiaSystemWidgetController;

	UPROPERTY(EditDefaultsOnly, Category="UI|System")
	TObjectPtr<UMetropiaOptionWidgetController> OptionWidgetControllerComponent;

	UPROPERTY(EditDefaultsOnly, Category="UI|Combat")
	TObjectPtr<UMetropiaCombatSystemWidgetController> CombatSystemWidgetControllerComponent;

	UPROPERTY(EditDefaultsOnly, Category="UI|Combat")
	TObjectPtr<UMetropiaInteractionWidgetController> InteractionWidgetControllerComponent;

	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Death", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCombatDeathEffectController> CombatDeathEffectController;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMetropiaInventoryControllerComponent> InventoryControllerComponent;
	METROPIA_ACTOR_COMPONENT(UMetropiaInventoryControllerComponent, InventoryControllerComponent);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UInv_InventoryComponent> PlayerInventoryComponent;
	METROPIA_ACTOR_COMPONENT(UInv_InventoryComponent, PlayerInventoryComponent);

	// 디버그 치트 컴포넌트(Plastic Cheats)
	UPROPERTY(VisibleAnywhere, Category="Cheat", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMetropiaCheatControllerComponent> CheatControllerComponent;
	
	// 장전 크로스헤어위젯 컨트롤러
	UPROPERTY(VisibleAnywhere, Category="UI|Reload")
	TObjectPtr<UMetropiaReloadWidgetController> ReloadWidgetControllerComponent;
};
