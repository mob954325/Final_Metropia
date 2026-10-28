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

#include "Components/MeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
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
		return true;
	}

	StockSubsystem->AddStock(IngredientType, 1);
	return false;
}

void AMetropiaIngredientSpawner::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
	bIsFocused = bFocused;
	if (!IsInteractionAllowed())
	{
		// 영업 중이 아니면 안내 위젯과 포커스 오버레이를 숨긴다.
		Super::SetInteractionFocused_Implementation(Interactor, false);
		ApplyStockVisualState();
		return;
	}

	if (bOutOfStock)
	{
		Super::SetInteractionFocused_Implementation(Interactor, false);
		ApplyStockVisualState();
		return;
	}

	Super::SetInteractionFocused_Implementation(Interactor, bFocused);
	// 부모는 SpawnerMesh에만 오버레이를 걸므로 하위 메시도 같은 값으로 맞춘다.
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
	if (bIsFocused)
	{
		SetInteractionFocused_Implementation(nullptr, true);
	}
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
	UMetropiaInteractionActionWidget::SetComponentVisibility(
		PromptWidget, bIsFocused && !bOutOfStock && IsInteractionAllowed());

	// 재고가 있으면 재료 액터, 없으면 뚜껑 액터만 렌더링한다. 레벨 배치 액터는 복제되지 않으므로 각 머신이 직접 바꾼다.
	SetActorsHidden(IngredientActors, bOutOfStock);
	SetActorsHidden(RidActors, !bOutOfStock);

	UMaterialInterface* OverlayMaterial = bOutOfStock
		? OutOfStockOverlayMaterial.Get()
		: (bIsFocused && IsInteractionAllowed() ? FocusOverlayMaterial.Get() : nullptr);

	// 부모는 SpawnerMesh에만 오버레이를 걸므로 BP에서 붙인 자식 메시와 배열 액터에도 같은 값을 적용한다.
	ForEachComponent<UMeshComponent>(false, [OverlayMaterial](UMeshComponent* MeshComponent)
	{
		MeshComponent->SetOverlayMaterial(OverlayMaterial);
	});
	SetActorsOverlay(IngredientActors, OverlayMaterial);
	SetActorsOverlay(RidActors, OverlayMaterial);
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

