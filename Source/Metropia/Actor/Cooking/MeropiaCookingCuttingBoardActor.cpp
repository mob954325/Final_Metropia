/*
* [261105] 포커스 외곽선 후처리를 레벨 시작 때 카메라에 미리 붙여 첫 포커스 때 화면 번쩍임 제거(KAN-1131)
* @date 2026-11-05
*/
/*
* [261029] 영업 종료 시 도마 위 김밥과 완료 지연을 정리하고 진행도 위젯 즉시 숨김
* @date 2026-10-29
*/
/*
<<<<<<< .mine* [261028] 연타 안내가 떠 있는 동안 칼질하는 플레이어의 머리 위 재료 소지 패널 숨김(KAN-1093)
=======* [261028] 도마 조리 가능 조건을 유지하면서 반투명 오버레이를 스텐실 후처리 외곽선으로 교체
* @date 2026-10-28
*/
/*
>>>>>>> .theirs* [261026] 장사가 끝나면 연타 안내를 끄고 다음 장사 시작 때 다시 계산(KAN-1052)
* [261027] 영업 시작·종료 시 연타 안내를 갱신하고 영업 중에만 표시
* [261027] 공통 숨김 처리로 안내 애니메이션 정지·복원을 먼저 완료* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 중복 include 정리
* [261023] 도마 위 아이템 크기(PlacedItemScale) 적용: 스폰 transform, 배치, 손질 실패 교체 경로
*/
// @date 2026-10-23
/*
* [261013] 배치된 가이드의 미설정 위젯 클래스와 화면 배치를 BP 템플릿에서 복구
* [261013] 손질 상태에 따른 연타 안내 표시와 입력 색상 점등 구현
* @date 2026-10-13
* [261016] 재료를 놓은 순간부터 썰기가 끝날 때까지 플레이어 이동 잠금 추가
* @date 2026-10-16
* [261019] 마지막 타격 후 김밥 획득 지연(ChopCompleteDelay, Finishing 상태) 추가
* @date 2026-10-19
* [261020] 연타 안내를 BP_InteractionActionWidget으로 교체: 컴포넌트를 이 위젯 클래스로 찾고 키·문장 전달, 입력마다 PlayFlash, 숨길 때 StopFlash
* [261020] 상호작용 가능 시(포커스, State가 Empty일 때만) 보이는 안내 위젯 PromptWidget 추가, 연타 안내 탐색에서 제외
* [261020] 영업 라운드 중에만 상호작용 가능하도록 제한, 영업 종료 시 이동 잠금 해제
* @date 2026-10-20
*/
#include "MeropiaCookingCuttingBoardActor.h"
#include "MetropiaCookingCameraPostProcess.h"
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"

#include "Camera/CameraShakeBase.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#include "Metropia/Character/MeropiaCookingLevelCharacter.h"
#include "Metropia/CollisionChannels.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Components/Cooking/MeropiaCookingProgressWidgetComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/UI/Cooking/WorldIconWidget.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionActionWidget.h"

AMeropiaCookingCuttingBoardActor::AMeropiaCookingCuttingBoardActor()
{
	QuestInteractionComponent = CreateDefaultSubobject<UQuestInteractionComponent>(TEXT("QuestInteractionComponent"));

	PrimaryActorTick.bCanEverTick = false;
		
	SceneRoot = CreateDefaultSubobject<USceneComponent>("SceneRoot");
	SetRootComponent(SceneRoot);
	
	TableMesh = CreateDefaultSubobject<UStaticMeshComponent>("TableMesh");
	TableMesh->SetupAttachment(SceneRoot);
	
	CuttingBoardMesh = CreateDefaultSubobject<UStaticMeshComponent>("CuttingBoardMesh");
	CuttingBoardMesh->SetupAttachment(TableMesh);
	
	ProgressWidget = CreateDefaultSubobject<UMeropiaCookingProgressWidgetComponent>("ProgressWidget");
	ProgressWidget->SetupAttachment(CuttingBoardMesh);

	// 어떤 재료를 놓아야 하는지 보여주는 아이콘.
	// 콜리전을 끄지 않으면 F키 오버랩 후보에 위젯 컴포넌트까지 걸릴 수 있다.
	GuideIconWidget = CreateDefaultSubobject<UWidgetComponent>("GuideIconWidget");
	GuideIconWidget->SetupAttachment(CuttingBoardMesh);
	GuideIconWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 상호작용 가능할 때만 보이는 안내. 위와 같은 이유로 콜리전을 끈다.
	PromptWidget = CreateDefaultSubobject<UWidgetComponent>("PromptWidget");
	PromptWidget->SetupAttachment(CuttingBoardMesh);
	PromptWidget->SetWidgetSpace(EWidgetSpace::Screen);
	PromptWidget->SetDrawAtDesiredSize(true);
	PromptWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PromptWidget->SetVisibility(false);
}

void AMeropiaCookingCuttingBoardActor::BeginPlay()
{
	Super::BeginPlay();

	// F키 상호작용/포커스 대상은 ECC_ItemTrace로 찾는다(AMetropiaItemSpawner와 동일). BP에 저장된 응답이
	// Ignore/Overlap이면 포커스 후보에서 빠지거나 불안정하므로, BP 설정과 무관하게 메시가 항상 막도록 보장한다.
	for (UStaticMeshComponent* Mesh : { TableMesh.Get(), CuttingBoardMesh.Get() })
	{
		if (IsValid(Mesh))
		{
			Mesh->SetCollisionResponseToChannel(ECC_ItemTrace, ECR_Block);

			/* 이전 구현 설명:
			// 포커스 오버레이(MI_FocusOverlay)는 Translucent라 Nanite 메시에는 그려지지 않는다.
			// 에셋은 그대로 두고 이 컴포넌트만 폴백 메시로 그려 오버레이가 보이게 한다.
			[261028] 후처리 외곽선으로 전환하여 Nanite 폴백을 강제하지 않는다. */
		}
	}

	// 포커스 외곽선 후처리를 레벨 시작 때 카메라에 미리 붙인다. 장사 중 첫 포커스에서 화면 가장자리가 번쩍이던 문제. ( 261105 : KAN-1131 )
	MetropiaCookingCameraPostProcess::WarmUp(this, FocusOverlayMaterial);

	// 포커스 표시는 각 머신의 로컬 시각 요소이므로 권한과 상관없이 바인딩한다.
	BindCustomerSpawner();

	// 아이콘은 로컬 시각 요소다. HasAuthority()로 가드하면 클라이언트에서 빈 아이콘이 남는다.
	RefreshGuideIcon();
	UpdateGuideIconVisibility();
	UpdateCuttingBoardGuideVisibility();
	ApplyPromptContent();
	UpdatePromptVisibility();
}

void AMeropiaCookingCuttingBoardActor::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
	// 이전 포커스 대상의 구독은 항상 정리한다. 포커스가 다른 플레이어로 바뀌어도 한 곳만 구독하도록 하기 위해서다.
	UnbindFocusedHeldComponent();
	bIsFocused = bFocused;
	UpdatePromptVisibility();

	if (bFocused && IsValid(Interactor))
	{
		FocusedHeldComponent = Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>();
		if (FocusedHeldComponent.IsValid())
		{
			FocusedHeldComponent->OnHeldItemChangedNative.AddUniqueDynamic(this, &ThisClass::RefreshFocusHighlight);
		}
	}

	RefreshFocusHighlight();
}

void AMeropiaCookingCuttingBoardActor::UnbindFocusedHeldComponent()
{
	if (FocusedHeldComponent.IsValid())
	{
		FocusedHeldComponent->OnHeldItemChangedNative.RemoveDynamic(this, &ThisClass::RefreshFocusHighlight);
	}
	FocusedHeldComponent.Reset();
}

void AMeropiaCookingCuttingBoardActor::LockChopperMovement(AActor* Interactor)
{
	AMeropiaCookingLevelCharacter* Chopper = Cast<AMeropiaCookingLevelCharacter>(Interactor);
	if (!bLockPlayerMovementWhileChopping || !IsValid(Chopper))
	{
		return;
	}

	ReleaseChopperMovement();
	LockedChopper = Chopper;
	Chopper->SetMovementLocked(true);
	// 연타 안내 표시는 재료를 놓을 때 이미 계산됐다. 칼질하는 플레이어가 정해졌으니 소지 패널 숨김을 다시 맞춘다(KAN-1093).
	UpdateChopperHeldPanel();
}

void AMeropiaCookingCuttingBoardActor::ReleaseChopperMovement()
{
	if (AMeropiaCookingLevelCharacter* Chopper = LockedChopper.Get())
	{
		Chopper->SetMovementLocked(false);
		Chopper->SetHeldPanelHiddenForChopping(false);
	}
	LockedChopper.Reset();
}

void AMeropiaCookingCuttingBoardActor::UpdateChopperHeldPanel()
{
	// [261028] 연타 안내가 떠 있는 동안 칼질하는 플레이어의 머리 위 재료 소지 패널을 숨긴다(KAN-1093).
	// 조건은 연타 안내 표시와 같다. 장사가 끝나 안내가 꺼지면 패널도 돌아온다.
	if (AMeropiaCookingLevelCharacter* Chopper = LockedChopper.Get())
	{
		// 마지막 타격 뒤 지연(Finishing) 동안에도 손은 비어 있고 이동 잠금이 유지되므로, 빈 패널이 잠깐 뜨지 않게 계속 숨긴다.
		const bool bChopping = State == EMeropiaCookingCuttingBoardState::IngredientPlaced
			|| State == EMeropiaCookingCuttingBoardState::Finishing;
		Chopper->SetHeldPanelHiddenForChopping(bChopping && IsValid(PlacedItemActor) && IsInteractionAllowed());
	}
}

bool AMeropiaCookingCuttingBoardActor::IsInteractionAllowed()
{
	BindCustomerSpawner();

	const AMetropiaCookingCustomerSpawner* CustomerSpawner = CachedCustomerSpawner.Get();
	// 손님 스포너가 없는 레벨(테스트 등)에서는 영업 상태를 알 수 없으므로 제한하지 않는다.
	return !IsValid(CustomerSpawner) || CustomerSpawner->IsRoundActive();
}

void AMeropiaCookingCuttingBoardActor::BindCustomerSpawner()
{
	if (CachedCustomerSpawner.IsValid())
	{
		return;
	}

	AMetropiaCookingCustomerSpawner* CustomerSpawner = Cast<AMetropiaCookingCustomerSpawner>(
		UGameplayStatics::GetActorOfClass(this, AMetropiaCookingCustomerSpawner::StaticClass()));
	if (!IsValid(CustomerSpawner))
	{
		return;
	}

	CachedCustomerSpawner = CustomerSpawner;
	CustomerSpawner->OnCustomerSpawnStartSignature.AddUniqueDynamic(this, &ThisClass::HandleCustomerSpawnStart);
	CustomerSpawner->OnCustomerSpawnEndSignature.AddUniqueDynamic(this, &ThisClass::HandleCustomerSpawnEnd);
}

void AMeropiaCookingCuttingBoardActor::HandleCustomerSpawnStart(const float Duration)
{
	UpdateCuttingBoardGuideVisibility();
	UpdatePromptVisibility();
	UpdateCuttingBoardGuideVisibility();
	RefreshFocusHighlight();
}

void AMeropiaCookingCuttingBoardActor::HandleCustomerSpawnEnd()
{
	// 영업이 끝나면 F로 썰기를 이어갈 수 없어 이동 잠금이 영구히 남을 수 있다.
	// 완료 지연 중에도 종료 후 김밥이 전달되지 않도록 예약부터 취소한다.
	GetWorldTimerManager().ClearTimer(ChopCompleteTimerHandle);
	PendingHandOverInteractor.Reset();
	AActor* ItemToDestroy = PlacedItemActor.Get();
	PlacedItemActor = nullptr;
	ChopProgress = 0;
	SetState(EMeropiaCookingCuttingBoardState::Empty);
	if (HasAuthority() && IsValid(ItemToDestroy))
	{
		ItemToDestroy->Destroy();
	}
	// 액터 제거만으로는 진행도 활성 상태가 바뀌지 않으므로 Empty 전환 후 바로 갱신한다.
	if (IsValid(ProgressWidget))
	{
		ProgressWidget->RefreshProgress();
	}
}

void AMeropiaCookingCuttingBoardActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearFocusOutline();

	if (AMetropiaCookingCustomerSpawner* CustomerSpawner = CachedCustomerSpawner.Get())
	{
		CustomerSpawner->OnCustomerSpawnStartSignature.RemoveDynamic(this, &ThisClass::HandleCustomerSpawnStart);
		CustomerSpawner->OnCustomerSpawnEndSignature.RemoveDynamic(this, &ThisClass::HandleCustomerSpawnEnd);
	}

	GetWorldTimerManager().ClearTimer(ChopCompleteTimerHandle);
	PendingHandOverInteractor.Reset();
	ReleaseChopperMovement();
	UnbindFocusedHeldComponent();
	Super::EndPlay(EndPlayReason);
}

void AMeropiaCookingCuttingBoardActor::RefreshFocusHighlight()
{
	ClearFocusOutline();
	// 포커스 중이면서 그 플레이어가 지금 조합(조리)할 수 있을 때만 하이라이트한다.
	const bool bCanCook = bIsFocused && IsInteractionAllowed()
		&& FocusedHeldComponent.IsValid() && CanCook(FocusedHeldComponent->GetOwner());
	// 표면 오버레이는 사용하지 않는다. 기존 컴포넌트에 남아 있는 값도 해제한다.
	for (UStaticMeshComponent* Mesh : { TableMesh.Get(), CuttingBoardMesh.Get() })
	{
		if (IsValid(Mesh))
		{
			Mesh->SetOverlayMaterial(nullptr);
		}
	}
	if (!bCanCook || !IsValid(FocusOverlayMaterial))
	{
		return;
	}

	const UMaterial* Material = FocusOverlayMaterial->GetMaterial();
	float StencilId = 0.f;
	if (!Material || Material->MaterialDomain != MD_PostProcess ||
		!FocusOverlayMaterial->GetScalarParameterValue(FMaterialParameterInfo(TEXT("StencilId")), StencilId))
	{
		return;
	}
	const int32 StencilValue = FMath::RoundToInt(StencilId);
	if (StencilValue < 1 || StencilValue > 255)
	{
		return;
	}

	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	const AActor* ViewTarget = IsValid(PlayerController) ? PlayerController->GetViewTarget() : nullptr;
	UCameraComponent* Camera = IsValid(ViewTarget) ? ViewTarget->FindComponentByClass<UCameraComponent>() : nullptr;
	if (!IsValid(Camera))
	{
		return;
	}
	Camera->AddOrUpdateBlendable(FocusOverlayMaterial, 1.f);

	for (UStaticMeshComponent* Mesh : { TableMesh.Get(), CuttingBoardMesh.Get() })
	{
		if (!IsValid(Mesh) || IsHidden() || !Mesh->IsVisible() || Mesh->bHiddenInGame)
		{
			continue;
		}
		FFocusDepthState& SavedState = FocusDepthStates.Add(Mesh);
		SavedState.bRenderCustomDepth = Mesh->bRenderCustomDepth;
		SavedState.StencilValue = Mesh->CustomDepthStencilValue;
		SavedState.StencilWriteMask = static_cast<uint8>(Mesh->CustomDepthStencilWriteMask);
		Mesh->SetCustomDepthStencilWriteMask(ERendererStencilMask::ERSM_Default);
		Mesh->SetCustomDepthStencilValue(StencilValue);
		Mesh->SetRenderCustomDepth(true);
	}
}

void AMeropiaCookingCuttingBoardActor::ClearFocusOutline()
{
	for (const auto& Entry : FocusDepthStates)
	{
		if (UStaticMeshComponent* Mesh = Entry.Key.Get())
		{
			Mesh->SetCustomDepthStencilValue(Entry.Value.StencilValue);
			Mesh->SetCustomDepthStencilWriteMask(
				static_cast<ERendererStencilMask>(Entry.Value.StencilWriteMask));
			Mesh->SetRenderCustomDepth(Entry.Value.bRenderCustomDepth);
		}
	}
	FocusDepthStates.Reset();
}

bool AMeropiaCookingCuttingBoardActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	// 1. 재료에 따라 반환할 아이템을 선택한다.
	// 2. 도마에는 무조건 김밥만 놓는다. (1에서 선택한 김밥을 놓음)
	// 3. 상호작용이 끝나면 플레이어에게 김밥을 준다.
	// 영업 전후에는 도마를 쓸 수 없다.
	if (!IsValid(Interactor) || !IsInteractionAllowed())
	{
		return false;
	}

	UMeropiaCookingHeldItemComponent* HeldItemComponent = Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>();
	if (!IsValid(HeldItemComponent))
	{
		return false;
	}
	
	
	switch (State)
	{
	case EMeropiaCookingCuttingBoardState::Empty:
		{
			// AActor* PlacedActor = HeldItemComponent->TryPutDown(GetActorTransform());
			
			// 기존 손에 잡은거 인터렉션
			// 플레이어가 가진 아이템을 가지고 아이템을 선택한다.
			AMeropiaCookingItemActor* resultKimbapItemActor = CheckIngredient(HeldItemComponent);
			if (resultKimbapItemActor)
			{
				HeldItemComponent->ClearHeldItems();
				PutActorOnItemPositionOffset(resultKimbapItemActor);
				// 직접 재료를 놓은 플레이어는 도마 앞에 있으므로 썰기가 끝날 때까지 이동을 막는다.
				// 던져서 닿은 재료(TryAcceptRawIngredient)는 이 경로를 타지 않아 잠그지 않는다.
				LockChopperMovement(Interactor);
				return true;
			}
			
			return false;
		}
	case EMeropiaCookingCuttingBoardState::IngredientPlaced:
		{			
			FlashCuttingBoardGuide();
			AdvanceChopProgress(Interactor);			
			ShakeCamera(Interactor);
			return true;
		}
	case EMeropiaCookingCuttingBoardState::Finishing:
		{
			// 마지막 타격 뒤 지연 중이다. 타이머가 끝날 때까지 F 입력은 무시한다.
			return false;
		}
	case EMeropiaCookingCuttingBoardState::Chopped:
		{
			// 완료 즉시 바로 플레이어가 가져간다 (261006 : 이성호)
			// 그때 손에 자리가 없었다면 완성품이 여기서 대기한다. 자리가 나면 F키로 가져간다.
			const AMeropiaCookingItemActor* ChoppedItem = Cast<AMeropiaCookingItemActor>(PlacedItemActor);
			if (!IsValid(ChoppedItem) || ChoppedItem->GetHoldingComponent())
			{
				// 완성품이 사라졌거나 누군가 직접 집어갔다면 도마를 비워 영구히 막히지 않게 한다.
				PlacedItemActor = nullptr;
				ChopProgress = 0;
				SetState(EMeropiaCookingCuttingBoardState::Empty);
				return false;
			}
			return TryHandOverPlacedItem(Interactor);
		}
	case EMeropiaCookingCuttingBoardState::Failed:
		{
			if (!IsValid(PlacedItemActor))
			{
				ChopProgress = 0;
				SetState(EMeropiaCookingCuttingBoardState::Empty);
				return false;
			}

			if (TryReplaceWithChoppedItem())
			{
				SetState(EMeropiaCookingCuttingBoardState::Chopped);
				return true;
			}

			if (HeldItemComponent->IsHolding() || !HeldItemComponent->TryPickUp(PlacedItemActor))
			{
				return false;
			}

			PlacedItemActor = nullptr;
			ChopProgress = 0;
			SetState(EMeropiaCookingCuttingBoardState::Empty);
			return true;
		}
	}

	return false;
}

bool AMeropiaCookingCuttingBoardActor::TryReceiveItem_Implementation(AActor* ItemActor)
{
	if (State != EMeropiaCookingCuttingBoardState::Empty)
	{
		return false;
	}
	
	return TryAcceptRawIngredient(ItemActor);
}

bool AMeropiaCookingCuttingBoardActor::CanAcceptItemType(
	const FGameplayTag ItemType) const
{
	return State == EMeropiaCookingCuttingBoardState::Empty
		&& ItemType.IsValid()
		&& (!RawIngredientTag.IsValid()
			|| ItemType.MatchesTag(RawIngredientTag));
}

void AMeropiaCookingCuttingBoardActor::PutActorOnItemPositionOffset(AMeropiaCookingItemActor* ItemActor)
{
	FVector ItemPosition = CuttingBoardMesh->GetComponentLocation() + ItemPositionOffset;

	// 던져서 닿은 재료처럼 이미 스폰된 아이템도 크기를 맞춘다. 물리를 켜기 전에 바꿔야 충돌 형태가 어긋나지 않는다.
	if (HasAuthority())
	{
		ItemActor->SetActorScale3D(PlacedItemScale);
	}
	ItemActor->SetPhysicsEnabled(true, false);
	ItemActor->SetActorLocation(ItemPosition);
	PlacedItemActor = ItemActor;
	SetState(EMeropiaCookingCuttingBoardState::IngredientPlaced);
	ChopProgress = 0;
}

bool AMeropiaCookingCuttingBoardActor::TryAcceptRawIngredient(AActor* ItemActor)
{
	AMeropiaCookingItemActor* CookingItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!IsValid(CookingItemActor) || !IsValid(CookingItemActor->GetItemComponent()))
	{
		return false;
	}

	if (!CanAcceptItemType(CookingItemActor->GetItemComponent()->GetItemManifest().GetItemType()))
	{
		return false;
	}

	PutActorOnItemPositionOffset(CookingItemActor);
	return true;
}

void AMeropiaCookingCuttingBoardActor::AdvanceChopProgress(AActor* Interactor)
{
	if (!HasAuthority())
	{
		return;
	}

	PlaySlice(ChopProgress); // 김밥 액터 시퀀스 재생 (261019 : 이성호)
	++ChopProgress;
	UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_Chop, FVector::ZeroVector);
	UE_LOG(LogTemp, Display, TEXT("Chop Progress : %d"), ChopProgress);
	if (ChopProgress < ChopPressesRequired)
	{
		return;
	}
	
	// 손질 완료
	if (ChopCompleteDelay > 0.f)
	{
		// 지연 동안 김밥은 도마 위에 남고 이동 잠금도 유지된다(SetState는 Finishing에서 잠금을 풀지 않는다).
		SetState(EMeropiaCookingCuttingBoardState::Finishing);
		PendingHandOverInteractor = Interactor;
		GetWorldTimerManager().SetTimer(ChopCompleteTimerHandle, this,
			&ThisClass::OnChopCompleteDelayElapsed, ChopCompleteDelay, false);
		return;
	}

	CompleteChop(Interactor);
}

void AMeropiaCookingCuttingBoardActor::OnChopCompleteDelayElapsed()
{
	if (State != EMeropiaCookingCuttingBoardState::Finishing)
	{
		return;
	}

	AActor* Interactor = PendingHandOverInteractor.Get();
	PendingHandOverInteractor.Reset();
	CompleteChop(Interactor);
}

void AMeropiaCookingCuttingBoardActor::CompleteChop(AActor* Interactor)
{
	// Finishing에서 이 함수를 벗어날 때는 반드시 상태를 바꿔야 한다. 남겨 두면 도마가 영구히 막히고 이동 잠금도 풀리지 않는다.
	const bool bFinishing = State == EMeropiaCookingCuttingBoardState::Finishing;

	UMeropiaCookingHeldItemComponent* HeldItemComponent = IsValid(Interactor)
		? Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>() : nullptr;
	if (!IsValid(HeldItemComponent))
	{
		UE_LOG(LogTemp, Error, TEXT("MeropiaCookingCuttingBoardActor::CompleteChop : interactor has no UMeropiaCookingHeldItemComponent"));
		if (bFinishing)
		{
			// 지연 중에 플레이어가 사라졌다면 완성품을 도마 위에 두고 다음 사람이 가져가게 한다.
			SetState(EMeropiaCookingCuttingBoardState::Chopped);
		}
		return;
	}
	// 빈 슬롯이 있어도 완성 음식과 재료는 함께 들 수 없어서, 연타 중 재료를 집은 플레이어는 김밥을 바로 받지 못한다.
	if (TryHandOverPlacedItem(Interactor))
	{
		return;
	}

	if (bFinishing || HeldItemComponent->IsFull() || !HeldItemComponent->CanHoldTogetherWithItem(PlacedItemActor))
	{
		// 손에 자리가 없거나 들고 있는 재료와 함께 들 수 없으면 완성품을 도마 위에 둔 채 대기한다.
		// 손을 비운 뒤 F키로 가져간다. IngredientPlaced/Finishing에 남겨 두면 이동 잠금이 풀리지 않는다.
		SetState(EMeropiaCookingCuttingBoardState::Chopped);
		return;
	}

	UE_LOG(LogTemp, Error, TEXT("MeropiaCookingCuttingBoardActor::CompleteChop : interactor failed to pick up item"));
}

bool AMeropiaCookingCuttingBoardActor::TryHandOverPlacedItem(AActor* Interactor)
{
	UMeropiaCookingHeldItemComponent* HeldItemComponent = IsValid(Interactor)
		? Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>() : nullptr;
	if (!IsValid(HeldItemComponent) || !IsValid(PlacedItemActor) || !HeldItemComponent->TryPickUp(PlacedItemActor))
	{
		return false;
	}

	PlacedItemActor = nullptr;
	ChopProgress = 0;
	SetState(EMeropiaCookingCuttingBoardState::Empty);
	return true;
}

bool AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem()
{
	AMeropiaCookingItemActor* OriginalItem = Cast<AMeropiaCookingItemActor>(PlacedItemActor);
	UClass* ReplacementClass = IsValid(OriginalItem) ? OriginalItem->ChoppedItemActorClass.Get() : nullptr;

	if (!HasAuthority())
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem requires authority. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	if (!IsValid(OriginalItem))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem has no valid original item. Item=%s Class=%s"),
			*GetNameSafe(PlacedItemActor), *GetNameSafe(ReplacementClass));
		return false;
	}

	if (!ReplacementClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem ChoppedItemActorClass is not set. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem has no valid world. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	AMeropiaCookingItemActor* ReplacementItem = SpawnPlacedItem(
		ReplacementClass,
		OriginalItem->GetActorTransform(),
		OriginalItem->GetOriginalItemScale());
	if (!IsValid(ReplacementItem))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingCuttingBoardActor::TryReplaceWithChoppedItem failed to spawn replacement. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	ReplacementItem->SetPhysicsEnabled(true, false);
	PlacedItemActor = ReplacementItem;
	OriginalItem->Destroy();
	return true;
}

void AMeropiaCookingCuttingBoardActor::ShakeCamera(AActor* Interactor)
{
	APawn* InteractorPawn = Cast<APawn>(Interactor);
	if (!InteractorPawn)
	{
		return;
	}
	
	APlayerController* PlayerController = Cast<APlayerController>(InteractorPawn->GetController());
	if (!PlayerController)
	{
		return;
	}
	
	APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager;
	if (!CameraManager)
	{
		return;
	}
	
	if (ChopCameraShakeClass)
	{
		CameraManager->StartCameraShake(ChopCameraShakeClass, ChopShakeScale);		
	}
}

/**
 * @brief 플레이어가 들고 있는 아이템을 확인하는 함수
 * @param heldComp 플레이어가 가지고 있는 HeldComponent
 */
AMeropiaCookingItemActor* AMeropiaCookingCuttingBoardActor::CheckIngredient(UMeropiaCookingHeldItemComponent* HeldComponent)
{
	const TSubclassOf<AMeropiaCookingItemActor> CookingItemClass = ResolveCookingItemClass(HeldComponent);
	UWorld* World = GetWorld();
	if (!HasAuthority() || !CookingItemClass || !IsValid(World))
	{
		return nullptr;
	}

	// 기존에는 도마 스케일이 그대로 아이템 원본 스케일이 되었으므로 그 값을 유지한다.
	return SpawnPlacedItem(CookingItemClass, GetActorTransform(), GetActorScale3D());
}

AMeropiaCookingItemActor* AMeropiaCookingCuttingBoardActor::SpawnPlacedItem(
	const TSubclassOf<AMeropiaCookingItemActor> ItemClass, const FTransform& BaseTransform, const FVector& OriginalScale) const
{
	UWorld* World = GetWorld();
	if (!ItemClass || !IsValid(World))
	{
		return nullptr;
	}

	// 액터 스폰 시 스케일은 클라이언트에도 전달되지만, 이후 SetActorScale3D는 복제되지 않는다.
	// 그래서 크기를 스폰 transform에 담고, 그 값이 원본 스케일로 저장되지 않도록 서버에서 되돌린다.
	// 클라이언트의 원본 스케일은 쓰이지 않는다(복원 경로가 모두 서버 전용).
	FTransform SpawnTransform = BaseTransform;
	SpawnTransform.SetScale3D(PlacedItemScale);

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMeropiaCookingItemActor* Item = World->SpawnActor<AMeropiaCookingItemActor>(ItemClass, SpawnTransform, SpawnParameters);
	if (IsValid(Item))
	{
		Item->SetOriginalItemScale(OriginalScale);
	}
	return Item;
}

TSubclassOf<AMeropiaCookingItemActor> AMeropiaCookingCuttingBoardActor::ResolveCookingItemClass(
	const UMeropiaCookingHeldItemComponent* HeldComponent) const
{
	if (!IsValid(HeldComponent))
	{
		return nullptr;
	}

	int32 KimbapCount = 0;
	bool bHasVegetable = false;
	bool bHasMeat = false;
	bool bHasEctoplasm = false;
	for (AMeropiaCookingItemActor* Item : HeldComponent->GetHeldAllItem())
	{
		if (!IsValid(Item) || !IsValid(Item->GetItemComponent()))
		{
			return nullptr;
		}
		const FGameplayTag ItemTag = Item->GetItemComponent()->GetItemManifest().GetItemType();
		if (ItemTag.MatchesTag(KimbapIngredientTag))
		{
			++KimbapCount;
		}
		else if (ItemTag.MatchesTag(VegetableIngredientTag))
		{
			bHasVegetable = true;
		}
		else if (ItemTag.MatchesTag(MeatIngredientTag))
		{
			bHasMeat = true;
		}
		else if (ItemTag.MatchesTag(EctoplasmIngredientTag))
		{
			bHasEctoplasm = true;
		}
		else
		{
			// 알 수 없는 재료나 완성품을 조합에 섞어 소비하지 않는다.
			return nullptr;
		}
	}

	if (KimbapCount != 1 || (bHasVegetable && bHasEctoplasm))
	{
		return nullptr;
	}
	if (bHasVegetable)
	{
		return bHasMeat ? VegitableMeatKimbap : VegitableKimbap;
	}
	if (bHasEctoplasm)
	{
		return bHasMeat ? MeatEctoplasmKimbap : EctoplasmKimbap;
	}
	return bHasMeat ? MeatKimbap : NormalKimbap;
}

bool AMeropiaCookingCuttingBoardActor::CanCook(AActor* Interactor) const
{
	const UMeropiaCookingHeldItemComponent* HeldComponent = IsValid(Interactor)
		? Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>() : nullptr;
	if (!IsValid(HeldComponent))
	{
		return false;
	}
	// 조리가 시작된 뒤에는 재료가 손에서 사라져도 연타 안내를 유지한다.
	return State == EMeropiaCookingCuttingBoardState::IngredientPlaced
		? IsValid(PlacedItemActor)
		: State == EMeropiaCookingCuttingBoardState::Empty && ResolveCookingItemClass(HeldComponent) != nullptr;
}

float AMeropiaCookingCuttingBoardActor::ComputeChopProgressRatio(const int32 Progress, const int32 Required) const
{
	if (Required <= 0)
	{
		return 0.f;
	}

	return FMath::Clamp(static_cast<float>(Progress) / static_cast<float>(Required), 0.f, 1.f);
}

float AMeropiaCookingCuttingBoardActor::GetCookingProgressRatio_Implementation() const
{
	return ComputeChopProgressRatio(ChopProgress, ChopPressesRequired);
}

bool AMeropiaCookingCuttingBoardActor::IsCookingProgressActive_Implementation() const
{
	// 마지막 타격 뒤 지연 동안에도 가득 찬 진행바를 보여준다.
	return State == EMeropiaCookingCuttingBoardState::IngredientPlaced
		|| State == EMeropiaCookingCuttingBoardState::Finishing;
}

bool AMeropiaCookingCuttingBoardActor::RefreshGuideIcon()
{
	if (!IsValid(GuideIconWidget))
	{
		return false;
	}

	UTexture2D* Icon = UMetropiaBlueprintFunctionLibrary::FindCatalogIconFromActorClass(GuideItemActorClass);
	if (!Icon)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingCuttingBoardActor::RefreshGuideIcon found no icon fragment. Class=%s Actor=%s"),
			*GetNameSafe(GuideItemActorClass),
			*GetNameSafe(this));
		return false;
	}

	// UWidgetComponent가 아직 유저 위젯을 만들지 않았을 수 있으므로 한 번 더 시도한다.
	// 아이콘은 한 번만 설정하면 되는 값이라, 여기서 포기하면 영구히 빈 아이콘으로 남는다.
	UUserWidget* UserWidget = GuideIconWidget->GetUserWidgetObject();
	if (!UserWidget)
	{
		GuideIconWidget->InitWidget();
		UserWidget = GuideIconWidget->GetUserWidgetObject();
	}

	UWorldIconWidget* IconWidget = Cast<UWorldIconWidget>(UserWidget);
	if (!IconWidget)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingCuttingBoardActor::RefreshGuideIcon could not resolve a UWorldIconWidget. "
				"Set GuideIconWidget's WidgetClass to a UWorldIconWidget based WBP. Actor=%s"),
			*GetNameSafe(this));
		return false;
	}

	IconWidget->SetIcon(Icon);
	return true;
}

void AMeropiaCookingCuttingBoardActor::SetState(const EMeropiaCookingCuttingBoardState NewState)
{
	State = NewState;
	// 완료(수령/대기)나 비움 등 썰기 상태를 벗어나는 모든 경로에서 이동 잠금을 푼다.
	// 마지막 타격 뒤 지연(Finishing) 동안에는 김밥을 받을 때까지 잠금을 유지한다.
	if (NewState != EMeropiaCookingCuttingBoardState::IngredientPlaced
		&& NewState != EMeropiaCookingCuttingBoardState::Finishing)
	{
		ReleaseChopperMovement();
	}
	UpdateGuideIconVisibility();
	UpdateCuttingBoardGuideVisibility();
	UpdatePromptVisibility();
	// CanCook은 도마 상태에도 의존하므로 상태가 바뀌면 하이라이트도 다시 계산한다.
	RefreshFocusHighlight();
}

void AMeropiaCookingCuttingBoardActor::UpdateGuideIconVisibility()
{
	if (IsValid(GuideIconWidget))
	{
		GuideIconWidget->SetVisibility(State != EMeropiaCookingCuttingBoardState::Empty);
	}
}

void AMeropiaCookingCuttingBoardActor::UpdateCuttingBoardGuideVisibility()
{
	if (!CuttingBoardGuideComponent.IsValid())
	{
		TInlineComponentArray<UWidgetComponent*> WidgetComponents(this);
		for (UWidgetComponent* WidgetComponent : WidgetComponents)
		{
			// PromptWidget도 같은 위젯 클래스를 쓰므로 연타 안내 탐색에서는 제외한다.
			if (!IsValid(WidgetComponent) || WidgetComponent == PromptWidget)
			{
				continue;
			}

			const UWidgetComponent* GuideTemplate = Cast<UWidgetComponent>(WidgetComponent->GetArchetype());
			TSubclassOf<UUserWidget> GuideClass = WidgetComponent->GetWidgetClass();
			if (!GuideClass && IsValid(GuideTemplate))
			{
				GuideClass = GuideTemplate->GetWidgetClass();
			}
			if (GuideClass && GuideClass->IsChildOf(UMetropiaInteractionActionWidget::StaticClass()))
			{
				// 컴포넌트 추가 당시의 빈 설정이 배치된 액터에 남아 있어도 BP 기본값으로 초기화한다.
				if (!WidgetComponent->GetWidgetClass() && IsValid(GuideTemplate))
				{
					WidgetComponent->SetWidgetSpace(GuideTemplate->GetWidgetSpace());
					WidgetComponent->SetDrawSize(GuideTemplate->GetDrawSize());
					WidgetComponent->SetDrawAtDesiredSize(GuideTemplate->GetDrawAtDesiredSize());
					WidgetComponent->SetRelativeLocation(GuideTemplate->GetRelativeLocation());
					WidgetComponent->SetWindowFocusable(GuideTemplate->GetWindowFocusable());
					WidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					WidgetComponent->SetGenerateOverlapEvents(false);
					WidgetComponent->SetWidgetClass(GuideClass);
					UE_LOG(LogTemp, Display, TEXT("CuttingBoard guide restored from Blueprint template. Actor=%s Class=%s"),
						*GetNameSafe(this), *GetNameSafe(GuideClass.Get()));
				}
				WidgetComponent->InitWidget();
				if (UMetropiaInteractionActionWidget* ActionWidget = Cast<UMetropiaInteractionActionWidget>(WidgetComponent->GetUserWidgetObject()))
				{
					ActionWidget->SetInteractionAction(CuttingBoardGuideInputAction, CuttingBoardGuideText);
				}
				CuttingBoardGuideComponent = WidgetComponent;
				break;
			}
		}
	}

	if (UWidgetComponent* GuideComponent = CuttingBoardGuideComponent.Get())
	{
		// [261026] 장사가 끝나면 재료와 진행도는 남겨 두되 연타 안내는 끈다(KAN-1052).
		const bool bShowGuide = State == EMeropiaCookingCuttingBoardState::IngredientPlaced
    		&& IsValid(PlacedItemActor) && IsInteractionAllowed();

		UMetropiaInteractionActionWidget::SetComponentVisibility(GuideComponent, bShowGuide);
	}

	UpdateChopperHeldPanel();
}

void AMeropiaCookingCuttingBoardActor::ApplyPromptContent()
{
	// 데디케이트 서버에는 위젯이 없다. WidgetClass가 없는 BP는 안내를 쓰지 않는 것이다.
	if (IsNetMode(NM_DedicatedServer) || !IsValid(PromptWidget) || !PromptWidget->GetWidgetClass())
	{
		return;
	}

	// UWidgetComponent가 아직 유저 위젯을 만들지 않았을 수 있으므로 한 번 더 시도한다.
	UMetropiaInteractionActionWidget* ActionWidget = Cast<UMetropiaInteractionActionWidget>(PromptWidget->GetUserWidgetObject());
	if (!ActionWidget)
	{
		PromptWidget->InitWidget();
		ActionWidget = Cast<UMetropiaInteractionActionWidget>(PromptWidget->GetUserWidgetObject());
	}

	if (ActionWidget)
	{
		ActionWidget->SetInteractionAction(PromptInputAction, PromptText);
	}
}

void AMeropiaCookingCuttingBoardActor::UpdatePromptVisibility()
{
	if (IsValid(PromptWidget))
	{
		UMetropiaInteractionActionWidget::SetComponentVisibility(PromptWidget, bIsFocused && State == EMeropiaCookingCuttingBoardState::Empty
			&& IsInteractionAllowed());
	}
}

void AMeropiaCookingCuttingBoardActor::FlashCuttingBoardGuide()
{
	if (UWidgetComponent* GuideComponent = CuttingBoardGuideComponent.Get())
	{
		GuideComponent->InitWidget();
		if (UMetropiaInteractionActionWidget* GuideWidget = Cast<UMetropiaInteractionActionWidget>(GuideComponent->GetUserWidgetObject()))
		{
			GuideWidget->PlayFlash();
		}
	}
}
