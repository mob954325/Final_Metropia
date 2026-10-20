/**
 * [261006]
 * 하이라이트 비활성화, 상호작용 인터페이스 내용 제거
 * [261019]
 * 로컬 플레이어가 아이템을 들고 있을 때 쓰레기통 위에 "G 버리기" 안내 위젯 표시
 * 아이템을 버릴 때 안내 위젯 점멸 트리거 추가
 * @date 2026-10-19
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "Metropia/Interface/MeropiaCookingItemReceiverInterface.h"
#include "Metropia/Interface/MetropiaInteractableInterface.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "MetropiaTrashCanActor.generated.h"

class AMeropiaCookingItemActor;
class UBillboardComponent;
class UMaterialInterface;
class UMeshComponent;
class UMeropiaCookingHeldItemComponent;
class USphereComponent;
class UTexture2D;
class UWidgetComponent;
/**
 * @brief 장사 레벨에 사용할 쓰레기통 엑터로 아이템을 감지하면 해당 아이템 엑터를 제거한다.
 * @details DropPointBillboard 위치가 캐릭터가 버린 아이템이 떨어지는 지점이다.
 *          플레이어가 포커스했을 때 그 플레이어가 아이템을 1개 이상 들고 있을 때만 메시를 하이라이트한다.
 * @author 이성호
 *
 */
UCLASS()
class METROPIA_API AMetropiaTrashCanActor : public AActor, public IMeropiaCookingItemReceiverInterface/*, public IMetropiaWorldInteractableInterface*/
{
	GENERATED_BODY()
	
public:	
	AMetropiaTrashCanActor();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void Tick(float DeltaSeconds) override;
	virtual bool TryReceiveItem_Implementation(AActor* ItemActor) override;
	// virtual bool TryWorldInteract_Implementation(AActor* Interactor) override;
	// virtual void SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused) override;

	// 버려지는 아이템을 떨어뜨릴 위치. 에디터/BP에서 컴포넌트를 옮겨 지점을 조정한다.
	UFUNCTION(BlueprintPure, Category="TrashCan|Drop")
	FVector GetDropLocation() const;

	// 아이템을 DropPointBillboard 위치에서 아래로 떨어뜨려 DiscardDestroyDelay초 뒤 제거하고,
	// 다 떨어지는 순간 쓰레기통이 먹는 듯한 스케일 펄스를 재생한다.
	// 이미 손에서 분리된(들고 있지 않은) 아이템만 넘겨야 한다. 서버에서만 동작한다.
	UFUNCTION(BlueprintCallable, Category="TrashCan|Drop")
	bool DropAndDiscardItem(AMeropiaCookingItemActor* ItemActor);

	// 쓰레기통 메시가 눌렸다 돌아오는 "꿀꺽" 스케일 펄스를 재생한다.
	UFUNCTION(BlueprintCallable, Category="TrashCan|Eat")
	void PlayEatPulse();

	// 펄스 강도 곡선(0~1). 빠르게 정점(1)에 올랐다가 천천히 0으로 돌아온다.
	static float ComputeEatPulseEnvelope(float Elapsed, float Duration);

	// 하이라이트될 때 모든 메시(MainMesh, BP에서 추가한 뚜껑 등)에 덮어씌우는 머티리얼. AMetropiaItemSpawner::FocusOverlayMaterial과 같은 용도다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TrashCan|Focus")
	TObjectPtr<UMaterialInterface> FocusOverlayMaterial;

	// true면 포커스 여부와 상관없이 로컬 플레이어가 아이템을 1개 이상 들고 있을 때 하이라이트한다.
	// false면 플레이어가 이 쓰레기통을 포커스했고 아이템을 들고 있을 때만 하이라이트한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TrashCan|Focus")
	bool bIgnoreFocus = true;

	// bIgnoreFocus일 때 하이라이트 기준이 되는 로컬 플레이어(첫 PlayerController의 Pawn)의 HeldComponent를 다시 찾아 구독한다.
	// 플레이어가 늦게 빙의되거나 Pawn이 바뀌는 경우를 위해 타이머가 주기적으로 호출한다.
	UFUNCTION(BlueprintCallable, Category="TrashCan|Focus")
	void RefreshLocalPlayerHeldComponent();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="TrashCan|Drop")
	TObjectPtr<UBillboardComponent> DropPointBillboard;

	// 아이템을 들고 있을 때 쓰레기통 위에 보이는 "G 버리기" 안내 위젯. WidgetClass는 BP에서
	// UMetropiaInteractionActionWidget 기반 WBP(BP_InteractionActionWidget)로 지정한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="TrashCan|Prompt")
	TObjectPtr<UWidgetComponent> PromptWidget;

	// 안내 위젯에 표시할 키의 입력 액션 행(IADT_Interaction의 Discard)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TrashCan|Prompt",
		meta=(RowType="/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle PromptInputAction;

	// 안내 위젯에 표시할 문장
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TrashCan|Prompt")
	FText PromptText;

	// 안내 위젯에 표시할 아이콘(선택)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TrashCan|Prompt")
	TObjectPtr<UTexture2D> PromptIcon;

	// 아이템을 버릴 때 안내 위젯을 점멸시킨다. 마지막 아이템을 버려 위젯이 숨겨져야 하는 경우에도 점멸이 끝날 때까지는 보인다.
	// 서버에서 버리기가 실행될 때 호출되므로 쓰레기통이 복제되지 않는 한 서버(호스트) 화면에서만 보인다.
	UFUNCTION(BlueprintCallable, Category="TrashCan|Prompt")
	void PlayPromptFlash();

	// 아이템이 떨어지는 데 걸리는 시간(초). 이 시간이 지나면 제거된다. 0 이하면 즉시 제거한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TrashCan|Drop", meta=(ClampMin="0.0"))
	float DiscardDestroyDelay = 0.3f;

	// 드랍 지점에서 아래로 떨어지는 거리(cm).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TrashCan|Drop", meta=(ClampMin="0.0"))
	float DiscardFallDistance = 40.f;

	// 떨어지는 동안 아이템이 줄어드는 최종 배율. 1이면 줄지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TrashCan|Drop", meta=(ClampMin="0.01", ClampMax="1.0"))
	float DiscardFallEndScale = 0.4f;

	// 먹는 펄스 길이(초). 0 이하면 펄스를 재생하지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TrashCan|Eat", meta=(ClampMin="0.0"))
	float EatPulseDuration = 0.25f;

	// 펄스 정점에서 XY는 (1+값)배로 넓어지고 Z는 (1-값)배로 눌린다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="TrashCan|Eat", meta=(ClampMin="0.0", ClampMax="0.5"))
	float EatPulseStrength = 0.12f;

private:
	struct FFallingItem
	{
		TWeakObjectPtr<AMeropiaCookingItemActor> Item;
		FVector StartLocation = FVector::ZeroVector;
		float Elapsed = 0.f;
	};

	void UpdateFallingItems(float DeltaSeconds);
	void UpdateEatPulse(float DeltaSeconds);

	// 포커스 중인 플레이어가 든 아이템 수에 맞춰 오버레이를 켜고 끈다.
	UFUNCTION()
	void RefreshFocusHighlight();
	void UnbindFocusedHeldComponent();

	// 안내 위젯에 키/문장/아이콘을 전달한다.
	void ApplyPromptContent();

	// 로컬 플레이어(첫 PlayerController의 Pawn)의 HeldComponent를 찾아 구독한다. 늦은 빙의에 대비해 타이머가 반복 호출한다.
	void RefreshPromptHeldComponent();
	void UnbindPromptHeldComponent();

	// 로컬 플레이어가 아이템을 들고 있을 때만 안내 위젯을 보여준다.
	UFUNCTION()
	void RefreshPromptVisibility();

	TArray<FFallingItem> FallingItems;

	// 하이라이트 기준이 되는 플레이어의 HeldComponent. 들고 있는 아이템이 바뀔 때마다 하이라이트를 갱신한다.
	// bIgnoreFocus가 false면 이 쓰레기통을 포커스 중인 플레이어, true면 로컬 플레이어다.
	TWeakObjectPtr<UMeropiaCookingHeldItemComponent> FocusedHeldComponent;
	bool bIsFocused = false;
	FTimerHandle LocalPlayerRefreshTimer;

	// 안내 위젯 표시 기준이 되는 로컬 플레이어의 HeldComponent. 하이라이트용 FocusedHeldComponent와 별개다.
	TWeakObjectPtr<UMeropiaCookingHeldItemComponent> PromptHeldComponent;
	FTimerHandle PromptRefreshTimer;

	// 점멸이 끝나는 월드 시간. 이 시간 전까지는 아이템을 들고 있지 않아도 안내 위젯을 숨기지 않는다.
	float PromptFlashEndTime = 0.f;
	FTimerHandle PromptFlashEndTimer;

	// BeginPlay에 캡처하는 메시 원본 상대 스케일. 펄스는 항상 이 값을 기준으로 적용/복원한다.
	FVector MeshBaseScale = FVector::OneVector;
	float EatPulseElapsed = 0.f;
	bool bEatPulsePlaying = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrashCan", meta=(AllowPrivateAccess=true))
	TObjectPtr<USceneComponent> RootSceneComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "TrashCan", meta=(AllowPrivateAccess=true))
	TObjectPtr<UMeshComponent> MeshComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category= "TrashCan|Trigger", meta=(AllowPrivateAccess=true))
	TObjectPtr<USphereComponent> TriggerSphere; 
};
