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
#include "Player/Inv_PlayerControllerComponent.h"
#include "MetropiaPlayerController.generated.h"

class UMetropiaInputConfig;
struct FGameplayTag;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class UMetropiaAbilityInputComponent;
class UMetropiaBattleBoardInputComponent;

UENUM(BlueprintType)
enum class EMetropiaPlayerControllerState : uint8
{
	ECombat UMETA(DisplayName="Combat"),
	EBoard UMETA(DisplayName="Board")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLocalPlayerStateReadySignature, APlayerState*, PlayerState, AGameStateBase*, GameStateBase);

UCLASS()
class METROPIA_API AMetropiaPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintAssignable)
	FOnLocalPlayerStateReadySignature OnLocalPlayerStateReady;
	
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void OnServerReady();
	
	UFUNCTION(BlueprintCallable)
	void ChangePlayerControllerState(EMetropiaPlayerControllerState NewState);
protected:
	AMetropiaPlayerController();
	
	//인풋 제어 및 마우스 제어
	virtual void BeginPlay() override;
	virtual void OnRep_PlayerState() override;
	virtual void SetupInputComponent() override;

private:
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> MetropiaInputContext;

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
	TObjectPtr<UMetropiaInputConfig> MetropiaInputConfig;

	bool bHasSubmittedLocalPlayerInfo = false;

	void TrySubmitLocalPlayerInfo();
	
	void GameStateReadyBroadcast();

	UFUNCTION(Server, Reliable)
	void ServerSubmitLocalPlayerInfo(const FString& InPlayerName, const FString& InIpAddress);

	UPROPERTY(VisibleAnywhere, Category="Input|Ability")
	TObjectPtr<UMetropiaAbilityInputComponent> AbilityInputComponent;
	
	UPROPERTY(VisibleAnywhere, Category="Input|BattleBoard")
	TObjectPtr<UMetropiaBattleBoardInputComponent> BattleBoardInputComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UInv_PlayerControllerComponent> InventoryControllerComponent;
	METROPIA_ACTOR_COMPONENT(UInv_PlayerControllerComponent, InventoryControllerComponent);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UInv_InventoryComponent> PlayerInventoryComponent;
	METROPIA_ACTOR_COMPONENT(UInv_InventoryComponent, PlayerInventoryComponent);
};
