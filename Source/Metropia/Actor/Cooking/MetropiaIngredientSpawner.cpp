/*
* [261109] 재고 스포너도 재료를 집으면 상호작용 소리 재생, 재고 없는 스포너는 성공 후 재고 경로로 내려가지 않음
* @date 2026-11-09
*/
/*
* [261029] 영업 종료 시 아이콘과 안내 위젯을 숨기고 시작 시 표시 조건 갱신
* @date 2026-10-29
*/
/*
* [261028] 포커스 시 반투명 오버레이 대신 후처리 외곽선 적용, 해제 시 기존 스텐실 복원
* @date 2026-10-28
*/
/*
* [261027] 재고 소진 및 복제 갱신 시 상호작용 안내를 숨기고 재입고 시 표시 조건 재평가
* @date 2026-10-27
*/
/*
* [261006] 보유 재고 개수 복제 및 아이콘 위젯 개수 표시 추가
* [261016] 완성 음식을 들고 있으면 재고 차감 전에 재료 집기를 막음
* [261020] 영업 라운드 중에만 재료를 집을 수 있도록 제한
* [261023] 재고 유무에 따라 레벨 배치 액터 배열(IngredientActors/RidActors)의 가시성 전환, 오버레이를 배열 액터에도 적용
* [261026] 포커스/재고 소진 오버레이를 SpawnerMesh의 자식 메시를 포함한 스포너의 모든 메시에 적용
*/
#include "MetropiaIngredientSpawner.h"

#include "Camera/CameraComponent.h"
#include "Components/MeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionActionWidget.h"
#include "Metropia/UI/Cooking/MetropiaCookingStockIconWidget.h"

void AMetropiaIngredientSpawner::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMetropiaIngredientSpawner, bOutOfStock);
	DOREPLIFETIME(AMetropiaIngredientSpawner, StockCount);
}

void AMetropiaIngredientSpawner::BeginPlay()
{
	Super::BeginPlay();

	// 포커스 표시는 각 머신의 로컬 시각 요소이므로 권한과 상관없이 바인딩한다.
	BindCustomerSpawner();

	if (HasAuthority())
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UMeropiaCookingIngredientStockSubsystem* StockSubsystem =
				GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>())
			{
				StockSubsystem->OnStockChanged.AddUniqueDynamic(this, &ThisClass::HandleStockChanged);
			}
		}
		RefreshStockState();
	}
	else
	{
		if (IngredientType == EMeropiaCookingIngredientType::None)
		{
			bOutOfStock = false;
		}
		ApplyStockVisualState();
		RefreshStockCountWidget();
	}


}

void AMetropiaIngredientSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearFocusOutline();

	if (AMetropiaCookingCustomerSpawner* CustomerSpawner = CachedCustomerSpawner.Get())
	{
		CustomerSpawner->OnCustomerSpawnStartSignature.RemoveDynamic(this, &ThisClass::HandleCustomerSpawnStart);
		CustomerSpawner->OnCustomerSpawnEndSignature.RemoveDynamic(this, &ThisClass::HandleCustomerSpawnEnd);
	}

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UMeropiaCookingIngredientStockSubsystem* StockSubsystem =
			GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>())
		{
			StockSubsystem->OnStockChanged.RemoveDynamic(this, &ThisClass::HandleStockChanged);
		}
	}

	Super::EndPlay(EndPlayReason);
}

bool AMetropiaIngredientSpawner::TryWorldInteract_Implementation(AActor* Interactor)
{
	// 영업 전후에는 재료를 집을 수 없다. 재고 차감이나 아이템 지급보다 먼저 막는다.
	if (!IsInteractionAllowed())
	{
		return false;
	}

	if (IngredientType == EMeropiaCookingIngredientType::None)
	{
		bool isSuccessed = Super::TryWorldInteract_Implementation(Interactor);
		if (isSuccessed)
		{
			UMetropiaSoundFunctionLibrary::PlaySFX(this, InteractSoundID, GetActorLocation());
		}
		// 재고를 쓰지 않는 스포너는 여기서 끝낸다. 아래 재고 경로로 내려가면 아이템이 한 번 더 지급될 수 있다.
		return isSuccessed;
	}
	
	UGameInstance* GameInstance = GetGameInstance();	
	UMeropiaCookingIngredientStockSubsystem* StockSubsystem = IsValid(GameInstance)
		? GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>() : nullptr;
	
	if (!HasAuthority() || bOutOfStock || !ItemActorClass)
	{
		return false;
	}

	// 완성 음식을 들고 있으면 재료를 집을 수 없다. 재고를 차감했다 되돌리지 않도록 차감 전에 확인한다.
	const UMeropiaCookingHeldItemComponent* HeldItemComponent = IsValid(Interactor)
		? Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>() : nullptr;
	if (IsValid(HeldItemComponent) && !HeldItemComponent->CanHoldTogetherWithItemClass(ItemActorClass))
	{
		return false;
	}

	if (!IsValid(StockSubsystem) || !StockSubsystem->TryConsumeStock(IngredientType))
	{
		return false;
	}

	if (Super::TryWorldInteract_Implementation(Interactor))
	{
		// 재고를 쓰는 스포너(고기·야채 등)도 재료를 집으면 상호작용 소리를 낸다.
		UMetropiaSoundFunctionLibrary::PlaySFX(this, InteractSoundID, GetActorLocation());
		return true;
	}

	StockSubsystem->AddStock(IngredientType, 1);
	return false;
}

void AMetropiaIngredientSpawner::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
	bIsFocused = bFocused;
	// 부모의 표면 오버레이 경로를 거치지 않고 안내와 후처리 외곽선을 함께 갱신한다.
	ApplyStockVisualState();
}

bool AMetropiaIngredientSpawner::IsInteractionAllowed()
{
	BindCustomerSpawner();

	const AMetropiaCookingCustomerSpawner* CustomerSpawner = CachedCustomerSpawner.Get();
	// 손님 스포너가 없는 레벨(테스트 등)에서는 영업 상태를 알 수 없으므로 제한하지 않는다.
	return !IsValid(CustomerSpawner) || CustomerSpawner->IsRoundActive();
}

void AMetropiaIngredientSpawner::BindCustomerSpawner()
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

void AMetropiaIngredientSpawner::HandleCustomerSpawnStart(const float Duration)
{
	RefreshFocusState();
}

void AMetropiaIngredientSpawner::HandleCustomerSpawnEnd()
{
	RefreshFocusState();
}

void AMetropiaIngredientSpawner::RefreshFocusState()
{
	// 포커스 중인 스포너만 표시가 바뀐다. Interactor는 사용하지 않는다.
	// 영업 상태 변경은 포커스와 무관하게 모든 스포너의 아이콘에도 반영한다.
	ApplyStockVisualState();
}

void AMetropiaIngredientSpawner::HandleStockChanged(
	const EMeropiaCookingIngredientType ChangedType, const int32 NewCount)
{
	if (ChangedType == IngredientType)
	{
		RefreshStockState();
	}
}

void AMetropiaIngredientSpawner::RefreshStockState()
{
	if (!HasAuthority())
	{
		return;
	}
	if (IngredientType == EMeropiaCookingIngredientType::None)
	{
		bOutOfStock = false;
		ApplyStockVisualState();
		RefreshStockCountWidget();
		ForceNetUpdate();
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	const UMeropiaCookingIngredientStockSubsystem* StockSubsystem = IsValid(GameInstance) ? GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>() : nullptr;
	const int32 NewStockCount = IsValid(StockSubsystem) ? StockSubsystem->GetStockCount(IngredientType) : 0;
	const bool bNewOutOfStock = NewStockCount <= 0;
	if (bOutOfStock != bNewOutOfStock || StockCount != NewStockCount)
	{
		bOutOfStock = bNewOutOfStock;
		StockCount = NewStockCount;
		ForceNetUpdate();
	}
	ApplyStockVisualState();
	RefreshStockCountWidget();
}

void AMetropiaIngredientSpawner::OnRep_OutOfStock()
{
	ApplyStockVisualState();
}

void AMetropiaIngredientSpawner::OnRep_StockCount()
{
	RefreshStockCountWidget();
}

void AMetropiaIngredientSpawner::RefreshStockCountWidget()
{
	if (!IsValid(ItemIconWidget))
	{
		return;
	}

	UMetropiaCookingStockIconWidget* StockIconWidget =
		Cast<UMetropiaCookingStockIconWidget>(ItemIconWidget->GetUserWidgetObject());
	if (!StockIconWidget)
	{
		return;
	}

	// 재료 타입이 없는 스포너는 재고 개념이 없으므로 개수를 숨긴다.
	StockIconWidget->SetStockCountVisible(IngredientType != EMeropiaCookingIngredientType::None);
	StockIconWidget->SetStockCount(StockCount);
}

void AMetropiaIngredientSpawner::ApplyStockVisualState()
{
	// 재고 변경과 클라이언트 복제 수신 시에도 현재 포커스 및 영업 상태에 맞춰 안내를 갱신한다.
	const bool bInteractionAllowed = IsInteractionAllowed();
	if (IsValid(ItemIconWidget))
	{
		ItemIconWidget->SetVisibility(bInteractionAllowed);
	}
	UMetropiaInteractionActionWidget::SetComponentVisibility(
		PromptWidget, bIsFocused && !bOutOfStock && bInteractionAllowed);

	// 재고가 있으면 재료 액터, 없으면 뚜껑 액터만 렌더링한다. 레벨 배치 액터는 복제되지 않으므로 각 머신이 직접 바꾼다.
	SetActorsHidden(IngredientActors, bOutOfStock);
	SetActorsHidden(RidActors, !bOutOfStock);

	// 표면 오버레이는 재고 소진 표시에만 사용한다. 포커스는 별도의 후처리로 표시한다.
	UMaterialInterface* OverlayMaterial = bOutOfStock ? OutOfStockOverlayMaterial.Get() : nullptr;

	// 부모는 SpawnerMesh에만 오버레이를 걸므로 BP에서 붙인 자식 메시와 배열 액터에도 같은 값을 적용한다.
	ForEachComponent<UMeshComponent>(false, [OverlayMaterial](UMeshComponent* MeshComponent)
	{
		MeshComponent->SetOverlayMaterial(OverlayMaterial);
	});
	SetActorsOverlay(IngredientActors, OverlayMaterial);
	SetActorsOverlay(RidActors, OverlayMaterial);
	ApplyFocusOutline();
}

void AMetropiaIngredientSpawner::ClearFocusOutline()
{
	for (const auto& Entry : FocusDepthStates)
	{
		if (UMeshComponent* MeshComponent = Entry.Key.Get())
		{
			MeshComponent->SetCustomDepthStencilValue(Entry.Value.StencilValue);
			MeshComponent->SetCustomDepthStencilWriteMask(
				static_cast<ERendererStencilMask>(Entry.Value.StencilWriteMask));
			MeshComponent->SetRenderCustomDepth(Entry.Value.bRenderCustomDepth);
		}
	}
	FocusDepthStates.Reset();
}

void AMetropiaIngredientSpawner::ApplyFocusOutline()
{
	// 재고 변경으로 대상 메시가 숨겨진 경우에도 이전 스텐실을 먼저 복원한다.
	ClearFocusOutline();
	if (!bIsFocused || bOutOfStock || !IsInteractionAllowed() || !IsValid(FocusOverlayMaterial))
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
	// 공용 MI는 카메라에 중복 등록되지 않으며 대상 메시의 스텐실로 표시를 제어한다.
	Camera->AddOrUpdateBlendable(FocusOverlayMaterial, 1.f);

	const auto ApplyActorOutline = [this, StencilValue](AActor* Actor)
	{
		if (!IsValid(Actor) || Actor->IsHidden())
		{
			return;
		}
		Actor->ForEachComponent<UMeshComponent>(false, [this, StencilValue](UMeshComponent* MeshComponent)
		{
			if (MeshComponent->IsA<UWidgetComponent>() || !MeshComponent->IsVisible() || MeshComponent->bHiddenInGame)
			{
				return;
			}
			if (!FocusDepthStates.Contains(MeshComponent))
			{
				FFocusDepthState& State = FocusDepthStates.Add(MeshComponent);
				State.bRenderCustomDepth = MeshComponent->bRenderCustomDepth;
				State.StencilValue = MeshComponent->CustomDepthStencilValue;
				State.StencilWriteMask = static_cast<uint8>(MeshComponent->CustomDepthStencilWriteMask);
			}
			MeshComponent->SetCustomDepthStencilWriteMask(ERendererStencilMask::ERSM_Default);
			MeshComponent->SetCustomDepthStencilValue(StencilValue);
			MeshComponent->SetRenderCustomDepth(true);
		});
	};
	ApplyActorOutline(this);
	for (AActor* Actor : IngredientActors)
	{
		ApplyActorOutline(Actor);
	}
	for (AActor* Actor : RidActors)
	{
		ApplyActorOutline(Actor);
	}
}

void AMetropiaIngredientSpawner::SetActorsHidden(const TArray<TObjectPtr<AActor>>& Actors, const bool bHidden)
{
	for (AActor* Actor : Actors)
	{
		if (IsValid(Actor))
		{
			Actor->SetActorHiddenInGame(bHidden);
		}
	}
}

void AMetropiaIngredientSpawner::SetActorsOverlay(
	const TArray<TObjectPtr<AActor>>& Actors, UMaterialInterface* OverlayMaterial)
{
	for (AActor* Actor : Actors)
	{
		if (!IsValid(Actor))
		{
			continue;
		}

		Actor->ForEachComponent<UMeshComponent>(false, [OverlayMaterial](UMeshComponent* MeshComponent)
		{
			MeshComponent->SetOverlayMaterial(OverlayMaterial);
		});
	}
}

