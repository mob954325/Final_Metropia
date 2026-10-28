/*
* [261027] 영업 종료 후 소지품·점멸 상태와 무관하게 버리기 안내 숨김
* [261027] 모든 안내 숨김 경로에서 애니메이션 정지·복원을 먼저 완료
* @date 2026-10-27
*/
/*
* [261019] 아이템을 들고 있을 때 쓰레기통 위에 "G 버리기" 안내 위젯(WidgetComponent) 표시
* [261019] 아이템을 버릴 때 안내 위젯 점멸 트리거 추가
* @date 2026-10-19
*/

#include "MetropiaTrashCanActor.h"

#include "MeropiaCookingItemActor.h"
#include "Components/BillboardComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Actor/Cooking/MetropiaCookingCustomerSpawner.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Metropia/CollisionChannels.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionActionWidget.h"

AMetropiaTrashCanActor::AMetropiaTrashCanActor()
{
	// 낙하/펄스 연출 중에만 Tick을 켠다.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>("RootSceneComponent");
	RootComponent = RootSceneComponent;
	
	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>("MainMesh");
	MeshComponent->SetupAttachment(RootComponent);
	
	TriggerSphere = CreateDefaultSubobject<USphereComponent>("TriggerSphere");
	TriggerSphere->SetupAttachment(RootComponent);

	DropPointBillboard = CreateDefaultSubobject<UBillboardComponent>("DropPointBillboard");
	DropPointBillboard->SetupAttachment(RootComponent);
	DropPointBillboard->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	DropPointBillboard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DropPointBillboard->SetGenerateOverlapEvents(false);

	// 콜리전을 끄지 않으면 F키 오버랩 후보에 위젯 컴포넌트까지 걸릴 수 있다.
	PromptWidget = CreateDefaultSubobject<UWidgetComponent>("PromptWidget");
	PromptWidget->SetupAttachment(RootComponent);
	PromptWidget->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
	PromptWidget->SetWidgetSpace(EWidgetSpace::Screen);
	PromptWidget->SetDrawAtDesiredSize(true);
	PromptWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PromptWidget->SetVisibility(false);
}

void AMetropiaTrashCanActor::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(MeshComponent))
	{
		MeshBaseScale = MeshComponent->GetRelativeScale3D();
	}

	// F키 상호작용 대상은 ECC_ItemTrace로 찾는다(AMetropiaItemSpawner와 동일). BP에서 저장된 응답이 Ignore이고
	// TriggerSphere 반지름도 0이라 후보에서 빠지는 경우가 있어, BP 설정과 무관하게 메시가 항상 막도록 보장한다.
	TInlineComponentArray<UMeshComponent*> Meshes(this);
	for (UMeshComponent* Mesh : Meshes)
	{
		// UWidgetComponent도 UMeshComponent라서 안내 위젯은 충돌 후보에서 제외한다.
		if (Mesh == PromptWidget)
		{
			continue;
		}
		Mesh->SetCollisionResponseToChannel(ECC_ItemTrace, ECR_Block);
	}

	ApplyPromptContent();
	// 데디케이트 서버에는 로컬 플레이어도 위젯도 없다. 빙의가 BeginPlay보다 늦을 수 있어 주기적으로 다시 확인한다.
	if (!IsNetMode(NM_DedicatedServer))
	{
		RefreshPromptHeldComponent();
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(PromptRefreshTimer, this,
				&ThisClass::RefreshPromptHeldComponent, 0.25f, true);
		}
	}

	/*if (bIgnoreFocus)
	{
		// 포커스 정보가 없으므로 로컬 플레이어를 직접 찾아 구독한다. 빙의가 BeginPlay보다 늦을 수 있어 주기적으로 다시 확인한다.
		RefreshLocalPlayerHeldComponent();
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(LocalPlayerRefreshTimer, this,
				&ThisClass::RefreshLocalPlayerHeldComponent, 0.25f, true);
		}
	}*/
}

void AMetropiaTrashCanActor::RefreshLocalPlayerHeldComponent()
{
	if (!bIgnoreFocus)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const APlayerController* PlayerController = IsValid(World) ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = IsValid(PlayerController) ? PlayerController->GetPawn() : nullptr;
	UMeropiaCookingHeldItemComponent* HeldComponent = IsValid(Pawn)
		? Pawn->FindComponentByClass<UMeropiaCookingHeldItemComponent>() : nullptr;

	// 같은 컴포넌트를 계속 가리키면 아무것도 하지 않는다. 타이머가 자주 호출하기 때문이다.
	if (HeldComponent == FocusedHeldComponent.Get())
	{
		return;
	}

	UnbindFocusedHeldComponent();
	if (IsValid(HeldComponent))
	{
		FocusedHeldComponent = HeldComponent;
		HeldComponent->OnHeldItemChangedNative.AddUniqueDynamic(this, &ThisClass::RefreshFocusHighlight);
	}
	RefreshFocusHighlight();
}

/*void AMetropiaTrashCanActor::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
	// note : 쓰레기통은 상호작용으로 동작하지 않으므로 비활성화
	if (bIgnoreFocus)
	{
		// 하이라이트는 로컬 플레이어의 아이템 보유 여부만 따른다. 구독 대상도 바꾸지 않는다.
		bIsFocused = bFocused;
		return;
	}

	// 이전 포커스 대상의 구독은 항상 정리한다. 포커스가 다른 플레이어로 바뀌어도 한 곳만 구독하도록 하기 위해서다.
	UnbindFocusedHeldComponent();
	bIsFocused = bFocused;

	if (bFocused && IsValid(Interactor))
	{
		FocusedHeldComponent = Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>();
		if (FocusedHeldComponent.IsValid())
		{
			FocusedHeldComponent->OnHeldItemChangedNative.AddUniqueDynamic(this, &ThisClass::RefreshFocusHighlight);
		}
	}

	RefreshFocusHighlight();
}*/

void AMetropiaTrashCanActor::UnbindFocusedHeldComponent()
{
	if (FocusedHeldComponent.IsValid())
	{
		FocusedHeldComponent->OnHeldItemChangedNative.RemoveDynamic(this, &ThisClass::RefreshFocusHighlight);
	}
	FocusedHeldComponent.Reset();
}

void AMetropiaTrashCanActor::ApplyPromptContent()
{
	if (!IsValid(PromptWidget))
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

	if (!ActionWidget)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaTrashCanActor::ApplyPromptContent could not resolve a UMetropiaInteractionActionWidget. "
				"Set PromptWidget's WidgetClass to a UMetropiaInteractionActionWidget based WBP. Actor=%s"),
			*GetNameSafe(this));
		return;
	}

	ActionWidget->SetInteractionAction(PromptInputAction, PromptText, PromptIcon);
}

void AMetropiaTrashCanActor::RefreshPromptHeldComponent()
{
	const UWorld* World = GetWorld();
	const APlayerController* PlayerController = IsValid(World) ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = IsValid(PlayerController) ? PlayerController->GetPawn() : nullptr;
	UMeropiaCookingHeldItemComponent* HeldComponent = IsValid(Pawn)
		? Pawn->FindComponentByClass<UMeropiaCookingHeldItemComponent>() : nullptr;

	// 같은 컴포넌트를 계속 가리키면 아무것도 하지 않는다. 타이머가 자주 호출하기 때문이다.
	if (HeldComponent == PromptHeldComponent.Get())
	{
		// 소지품이 그대로여도 영업 상태 전환은 안내에 반영한다.
		RefreshPromptVisibility();
		return;
	}

	UnbindPromptHeldComponent();
	if (IsValid(HeldComponent))
	{
		PromptHeldComponent = HeldComponent;
		HeldComponent->OnHeldItemChangedNative.AddUniqueDynamic(this, &ThisClass::RefreshPromptVisibility);
	}
	RefreshPromptVisibility();
}

void AMetropiaTrashCanActor::UnbindPromptHeldComponent()
{
	if (PromptHeldComponent.IsValid())
	{
		PromptHeldComponent->OnHeldItemChangedNative.RemoveDynamic(this, &ThisClass::RefreshPromptVisibility);
	}
	PromptHeldComponent.Reset();
}

void AMetropiaTrashCanActor::RefreshPromptVisibility()
{
	if (!IsValid(PromptWidget))
	{
		return;
	}

	const UWorld* World = GetWorld();
	const bool bFlashing = IsValid(World) && World->GetTimeSeconds() < PromptFlashEndTime;
	const AMetropiaCookingCustomerSpawner* CustomerSpawner = Cast<AMetropiaCookingCustomerSpawner>(
		UGameplayStatics::GetActorOfClass(this, AMetropiaCookingCustomerSpawner::StaticClass()));
	const bool bRoundAllowed = !IsValid(CustomerSpawner) || CustomerSpawner->IsRoundActive();
	if (!bRoundAllowed)
	{
		PromptFlashEndTime = 0.f;
		GetWorldTimerManager().ClearTimer(PromptFlashEndTimer);
	}
	UMetropiaInteractionActionWidget::SetComponentVisibility(PromptWidget, bRoundAllowed
		&& (bFlashing || (PromptHeldComponent.IsValid() && PromptHeldComponent->IsHolding())));
}

void AMetropiaTrashCanActor::PlayPromptFlash()
{
	UWorld* World = GetWorld();
	UMetropiaInteractionActionWidget* ActionWidget = IsValid(PromptWidget)
		? Cast<UMetropiaInteractionActionWidget>(PromptWidget->GetUserWidgetObject()) : nullptr;
	if (!IsValid(World) || !ActionWidget)
	{
		return;
	}

	ActionWidget->PlayFlash();

	// 마지막 아이템을 버리면 곧바로 숨겨지므로 점멸이 끝난 뒤에 숨기도록 시간을 건다.
	const float FlashDuration = ActionWidget->GetFlashDuration();
	PromptFlashEndTime = World->GetTimeSeconds() + FlashDuration;
	World->GetTimerManager().SetTimer(PromptFlashEndTimer, this, &ThisClass::RefreshPromptVisibility, FlashDuration, false);
	RefreshPromptVisibility();
}

void AMetropiaTrashCanActor::RefreshFocusHighlight()
{
	// 아이템이 없으면 버릴 것이 없으므로 포커스 중이어도 하이라이트하지 않는다. bIgnoreFocus면 포커스 여부는 보지 않는다.
	const bool bHasHeldItem = FocusedHeldComponent.IsValid() && FocusedHeldComponent->IsHolding();
	UMaterialInterface* OverlayMaterial = (bIgnoreFocus || bIsFocused) && bHasHeldItem ? FocusOverlayMaterial.Get() : nullptr;

	// 몸체(MainMesh)뿐 아니라 BP에서 추가한 뚜껑 같은 메시도 함께 하이라이트한다.
	TInlineComponentArray<UMeshComponent*> Meshes(this);
	for (UMeshComponent* Mesh : Meshes)
	{
		Mesh->SetOverlayMaterial(OverlayMaterial);
	}
}

FVector AMetropiaTrashCanActor::GetDropLocation() const
{
	return IsValid(DropPointBillboard) ? DropPointBillboard->GetComponentLocation() : GetActorLocation();
}

bool AMetropiaTrashCanActor::DropAndDiscardItem(AMeropiaCookingItemActor* ItemActor)
{
	if (!HasAuthority() || !IsValid(ItemActor))
	{
		return false;
	}

	PlayPromptFlash();

	// 손에서 분리된 아이템은 숨겨진 채 남아 있으므로 드랍 지점에 보이게 옮긴다.
	// 물리를 꺼 두어 제거되기 전에 다른 수신처(조리대 등)가 아이템을 가로채지 못하게 한다.
	ItemActor->SetActorLocation(GetDropLocation(), false, nullptr, ETeleportType::TeleportPhysics);
	ItemActor->SetActorScale3D(ItemActor->GetOriginalItemScale());
	ItemActor->SetPhysicsEnabled(true, false);

	if (DiscardDestroyDelay <= 0.0f)
	{
		PlayEatPulse();
		return ItemActor->Destroy();
	}

	// 낙하 연출은 Tick에서 진행한다. 같은 아이템이 다시 들어오면 처음부터 다시 시작한다.
	FallingItems.RemoveAll([ItemActor](const FFallingItem& Entry) { return Entry.Item == ItemActor; });
	FFallingItem& Falling = FallingItems.AddDefaulted_GetRef();
	Falling.Item = ItemActor;
	Falling.StartLocation = GetDropLocation();
	SetActorTickEnabled(true);
	return true;
}

float AMetropiaTrashCanActor::ComputeEatPulseEnvelope(const float Elapsed, const float Duration)
{
	if (Duration <= 0.f)
	{
		return 0.f;
	}

	const float T = FMath::Clamp(Elapsed / Duration, 0.f, 1.f);
	if (T >= 1.f)
	{
		return 0.f;
	}

	constexpr float PeakRatio = 0.3f;

	if (T < PeakRatio)
	{
		// 빠르게 눌린다(ease-out).
		const float U = T / PeakRatio;
		return 1.f - FMath::Pow(1.f - U, 2.f);
	}

	// 천천히 원래 크기로 돌아온다(ease-out).
	const float U = (T - PeakRatio) / (1.f - PeakRatio);
	return 1.f - (1.f - FMath::Pow(1.f - U, 2.f));
}

void AMetropiaTrashCanActor::PlayEatPulse()
{
	if (!IsValid(MeshComponent) || EatPulseDuration <= 0.f)
	{
		return;
	}

	// 연출이 겹쳐도 기준 스케일(MeshBaseScale)은 BeginPlay 값 그대로라 크기가 누적되지 않는다.
	EatPulseElapsed = 0.f;
	bEatPulsePlaying = true;
	SetActorTickEnabled(true);
}

void AMetropiaTrashCanActor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateFallingItems(DeltaSeconds);
	UpdateEatPulse(DeltaSeconds);

	if (FallingItems.IsEmpty() && !bEatPulsePlaying)
	{
		SetActorTickEnabled(false);
	}
}

void AMetropiaTrashCanActor::UpdateFallingItems(const float DeltaSeconds)
{
	for (int32 Index = FallingItems.Num() - 1; Index >= 0; --Index)
	{
		FFallingItem& Falling = FallingItems[Index];
		AMeropiaCookingItemActor* Item = Falling.Item.Get();
		if (!IsValid(Item))
		{
			FallingItems.RemoveAtSwap(Index);
			continue;
		}

		Falling.Elapsed += DeltaSeconds;
		const float T = FMath::Clamp(Falling.Elapsed / DiscardDestroyDelay, 0.f, 1.f);

		// 중력처럼 점점 빨라지도록 ease-in(T^2)으로 내려보낸다.
		const float Eased = T * T;
		const FVector NewLocation = Falling.StartLocation - FVector(0.f, 0.f, DiscardFallDistance * Eased);
		Item->SetActorLocation(NewLocation, false, nullptr, ETeleportType::TeleportPhysics);
		Item->SetActorScale3D(Item->GetOriginalItemScale() * FMath::Lerp(1.f, DiscardFallEndScale, Eased));

		if (T < 1.f)
		{
			continue;
		}

		// 다 떨어졌다: 아이템을 삼키고 쓰레기통이 꿀꺽하는 펄스를 준다.
		Item->Destroy();
		FallingItems.RemoveAtSwap(Index);
		PlayEatPulse();
	}
}

void AMetropiaTrashCanActor::UpdateEatPulse(const float DeltaSeconds)
{
	if (!bEatPulsePlaying)
	{
		return;
	}

	if (!IsValid(MeshComponent))
	{
		bEatPulsePlaying = false;
		return;
	}

	EatPulseElapsed += DeltaSeconds;
	if (EatPulseElapsed >= EatPulseDuration)
	{
		// 곱셈 결과가 아니라 저장해 둔 원본 값 자체로 정확히 복원한다.
		MeshComponent->SetRelativeScale3D(MeshBaseScale);
		bEatPulsePlaying = false;
		return;
	}

	const float Amount = EatPulseStrength * ComputeEatPulseEnvelope(EatPulseElapsed, EatPulseDuration);
	MeshComponent->SetRelativeScale3D(MeshBaseScale * FVector(1.f + Amount, 1.f + Amount, 1.f - Amount));
}

void AMetropiaTrashCanActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LocalPlayerRefreshTimer);
		World->GetTimerManager().ClearTimer(PromptRefreshTimer);
		World->GetTimerManager().ClearTimer(PromptFlashEndTimer);
	}
	UnbindFocusedHeldComponent();
	UnbindPromptHeldComponent();

	// 떨어지는 도중 쓰레기통이 사라져도 아이템이 월드에 남지 않게 정리한다.
	for (const FFallingItem& Falling : FallingItems)
	{
		if (AMeropiaCookingItemActor* Item = Falling.Item.Get())
		{
			Item->Destroy();
		}
	}
	FallingItems.Empty();

	Super::EndPlay(EndPlayReason);
}

bool AMetropiaTrashCanActor::TryReceiveItem_Implementation(AActor* ItemActor)
{
	if (!ItemActor)
	{
		return false;
	}
	
	AMeropiaCookingItemActor* TargetItemActor = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!TargetItemActor)
	{
		return false;
	}
	
	UWorld* World = GetWorld();
	if(!World)
	{
		return false;
	}
	
	return World->DestroyActor(TargetItemActor);
}

/*bool AMetropiaTrashCanActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	// 들고 있는 모든 아이템을 제거한다.	
	if (!Interactor)
	{
		return false;
	}
	
	UMeropiaCookingHeldItemComponent* heldComponent = Interactor->GetComponentByClass<UMeropiaCookingHeldItemComponent>();
	if (!heldComponent)
	{
		return false;
	}
		
	TArray<AMeropiaCookingItemActor*> heldItems = heldComponent->GetHeldAllItem();
	for (AMeropiaCookingItemActor* ItemActor : heldItems)
	{
		heldComponent->TryDiscardItem(ItemActor);		
	}
		
	return true;	
}*/
