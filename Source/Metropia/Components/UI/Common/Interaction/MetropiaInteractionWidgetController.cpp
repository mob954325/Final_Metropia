/*
* [261002] 상호작용 컨트롤러 주입과 대상 포커스에 따른 위젯 생성 및 표시 구현
* [261002] PC 공유 위젯으로 변경하고 액터 데이터 컴포넌트의 변경 이벤트 구독
* [261002] PC의 숨김 상태로 인한 화면 위젯 미표시를 표시 전용 액터로 해결
* @date 2026-10-02
* [261005] 화면 공간 오프셋을 위젯 렌더 위치에 적용하고 런타임 변경 지원
* [261005] 표시 대상이 소유한 유효한 데이터 컴포넌트가 있을 때만 위젯 표시
* @date 2026-10-05
* 이전 초기화 경로: 초기화 이벤트에서 다시 조회해도 중복 생성이나 재귀 호출이 발생하지 않게 한다.
*/

#include "MetropiaInteractionWidgetController.h"

#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/Components/Interaction/MetropiaInteractionDataComponent.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionActionBar.h"

UMetropiaInteractionWidgetController::UMetropiaInteractionWidgetController()
{
	PrimaryComponentTick.bCanEverTick = false;
	InteractionWidgetClass = TSoftClassPtr<UMetropiaInteractionActionBar>(FSoftObjectPath(
		TEXT("/Game/Blueprints/UI/Common/Interaction/WBP_InteractionActionBar.WBP_InteractionActionBar_C")));
}

UMetropiaInteractionWidgetController* UMetropiaInteractionWidgetController::FindOrCreateForPlayer(
	APlayerController* PlayerController)
{
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController() ||
		!IsValid(PlayerController->GetWorld()) || PlayerController->GetWorld()->IsNetMode(NM_DedicatedServer))
	{
		return nullptr;
	}

	UMetropiaInteractionWidgetController* Controller =
		PlayerController->FindComponentByClass<UMetropiaInteractionWidgetController>();
	if (!IsValid(Controller))
	{
		Controller = NewObject<UMetropiaInteractionWidgetController>(PlayerController);
		PlayerController->AddInstanceComponent(Controller);
		Controller->RegisterComponent();
	}
	return IsValid(Controller) ? Controller : nullptr;
}

void UMetropiaInteractionWidgetController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReleaseInteractionWidget();
	Super::EndPlay(EndPlayReason);
}

bool UMetropiaInteractionWidgetController::ShowInteraction(AActor* TargetActor)
{
	APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController() ||
		!PlayerController->GetLocalPlayer() || !IsValid(GetWorld()) || GetWorld()->IsNetMode(NM_DedicatedServer) ||
		!IsValid(TargetActor) || !TargetActor->Implements<UMetropiaWorldInteractableInterface>() ||
		!IsValid(TargetActor->GetRootComponent()))
	{
		HideInteraction();
		return false;
	}

	UMetropiaInteractionDataComponent* TargetData =
		IMetropiaWorldInteractableInterface::Execute_GetInteractionDataComponent(TargetActor);
	// 대상 액터 자신의 데이터 컴포넌트가 없으면 이전 표시도 숨긴다.
	if (!IsValid(TargetData) || TargetData->GetOwner() != TargetActor)
	{
		HideInteraction();
		return false;
	}

	const bool bTargetChanged = InteractionTarget.Get() != TargetActor || InteractionData.Get() != TargetData;
	if (bTargetChanged)
	{
		HideInteraction();
		InteractionTarget = TargetActor;
		InteractionData = TargetData;
		TargetActor->OnDestroyed.AddUniqueDynamic(this, &ThisClass::HandleTargetDestroyed);
		TargetData->OnInteractionDataChanged.AddUniqueDynamic(this, &ThisClass::RefreshInteractionData);
	}

	const bool bNeedsWidget = !IsValid(InteractionWidget) || !IsValid(InteractionWidgetComponent) ||
		!IsValid(InteractionWidgetAnchor);
	if (bNeedsWidget)
	{
		if (!CreateInteractionWidget(PlayerController, TargetActor->GetRootComponent()))
		{
			HideInteraction();
			return false;
		}
	}
	else if (bTargetChanged)
	{
		InteractionWidgetComponent->AttachToComponent(
			TargetActor->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		InteractionWidgetComponent->SetRelativeLocation(WidgetRelativeLocation);
	}

	if (bTargetChanged || bNeedsWidget)
	{
		RefreshInteractionData();
	}
	InteractionWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	return true;
}

void UMetropiaInteractionWidgetController::RefreshInteractionData()
{
	UMetropiaInteractionDataComponent* TargetData = InteractionData.Get();
	if (!IsValid(TargetData))
	{
		HideInteraction();
		return;
	}
	if (IsValid(InteractionWidget))
	{
		InteractionWidget->SetInteractionData(TargetData->GetTargetName(), TargetData->GetInteractionActions());
	}
}

void UMetropiaInteractionWidgetController::HideInteraction()
{
	if (AActor* TargetActor = InteractionTarget.Get())
	{
		TargetActor->OnDestroyed.RemoveDynamic(this, &ThisClass::HandleTargetDestroyed);
	}
	if (UMetropiaInteractionDataComponent* TargetData = InteractionData.Get())
	{
		TargetData->OnInteractionDataChanged.RemoveDynamic(this, &ThisClass::RefreshInteractionData);
	}
	InteractionTarget.Reset();
	InteractionData.Reset();

	if (IsValid(InteractionWidget))
	{
		InteractionWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (IsValid(InteractionWidgetComponent))
	{
		InteractionWidgetComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	}
}

void UMetropiaInteractionWidgetController::HandleTargetDestroyed(AActor* DestroyedActor)
{
	HideInteraction();
}

void UMetropiaInteractionWidgetController::SetWidgetScreenOffset(const FVector2D& InOffset)
{
	WidgetScreenOffset = InOffset;
	if (IsValid(InteractionWidget))
	{
		InteractionWidget->SetRenderTranslation(WidgetScreenOffset);
	}
}

bool UMetropiaInteractionWidgetController::CreateInteractionWidget(
	APlayerController* PlayerController, USceneComponent* AttachTarget)
{
	const TSubclassOf<UMetropiaInteractionActionBar> WidgetClass = InteractionWidgetClass.LoadSynchronous();
	if (!WidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[%s] 상호작용 행동 위젯 클래스를 불러오지 못했습니다."),
			*GetNameSafe(PlayerController));
		return false;
	}

	InteractionWidget = CreateWidget<UMetropiaInteractionActionBar>(PlayerController, WidgetClass);
	if (!IsValid(InteractionWidget))
	{
		return false;
	}
	// 대상 루트에 대한 상대 위치는 컴포넌트가, 투영 이후 화면 위치 보정은 위젯이 처리한다.
	SetWidgetScreenOffset(WidgetScreenOffset);
	InteractionWidget->SetVisibility(ESlateVisibility::Collapsed);

	if (!IsValid(InteractionWidgetComponent))
	{
		// 화면 공간 WidgetComponent는 소유 액터가 숨김 상태이면 화면에 등록되지 않는다.
		// PC가 컨트롤러를 관리하고, 표시 전용 액터 하나를 대상 사이에서 재사용한다.
		if (!IsValid(InteractionWidgetAnchor))
		{
			FActorSpawnParameters SpawnParameters;
			SpawnParameters.Owner = PlayerController;
			SpawnParameters.ObjectFlags |= RF_Transient;
			SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			InteractionWidgetAnchor = GetWorld()->SpawnActor<AActor>(
				AActor::StaticClass(), FTransform::Identity, SpawnParameters);
			if (!IsValid(InteractionWidgetAnchor))
			{
				InteractionWidget = nullptr;
				return false;
			}
			InteractionWidgetAnchor->SetReplicates(false);
		}

		InteractionWidgetComponent = NewObject<UWidgetComponent>(InteractionWidgetAnchor);
		InteractionWidgetAnchor->AddInstanceComponent(InteractionWidgetComponent);
		InteractionWidgetAnchor->SetRootComponent(InteractionWidgetComponent);
		InteractionWidgetComponent->SetRelativeLocation(WidgetRelativeLocation);
		InteractionWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
		InteractionWidgetComponent->SetDrawAtDesiredSize(true);
		InteractionWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		InteractionWidgetComponent->SetOwnerPlayer(PlayerController->GetLocalPlayer());
		InteractionWidgetComponent->SetWidget(InteractionWidget);
		InteractionWidgetComponent->RegisterComponent();
		InteractionWidgetComponent->AttachToComponent(
			AttachTarget, FAttachmentTransformRules::KeepRelativeTransform);
	}
	else
	{
		InteractionWidgetComponent->AttachToComponent(
			AttachTarget, FAttachmentTransformRules::KeepRelativeTransform);
		InteractionWidgetComponent->SetRelativeLocation(WidgetRelativeLocation);
		InteractionWidgetComponent->SetWidget(InteractionWidget);
	}
	return true;
}

void UMetropiaInteractionWidgetController::ReleaseInteractionWidget()
{
	HideInteraction();
	if (IsValid(InteractionWidgetComponent))
	{
		InteractionWidgetComponent->SetWidget(nullptr);
		InteractionWidgetComponent->DestroyComponent();
		InteractionWidgetComponent = nullptr;
	}
	if (IsValid(InteractionWidgetAnchor))
	{
		InteractionWidgetAnchor->Destroy();
		InteractionWidgetAnchor = nullptr;
	}
	InteractionWidget = nullptr;
}
