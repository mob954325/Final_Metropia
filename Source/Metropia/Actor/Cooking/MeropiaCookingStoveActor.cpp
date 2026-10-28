/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 중복 include 정리
*/
// @date 2026-10-23
#include "MeropiaCookingStoveActor.h"
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "MeropiaCookingItemActor.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Components/Cooking/MeropiaCookingProgressWidgetComponent.h"
#include "Metropia/Audio/MetropiaCookingSoundIds.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Metropia/UI/Cooking/WorldIconWidget.h"
#include "NiagaraComponent.h"
#include "TimerManager.h"

AMeropiaCookingStoveActor::AMeropiaCookingStoveActor()
{
	QuestInteractionComponent = CreateDefaultSubobject<UQuestInteractionComponent>(TEXT("QuestInteractionComponent"));

	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>("SceneRoot");
	SetRootComponent(SceneRoot);

	ProgressWidget = CreateDefaultSubobject<UMeropiaCookingProgressWidgetComponent>("ProgressWidget");
	ProgressWidget->SetupAttachment(SceneRoot);
	
	ItemOffsetSceneComponent = CreateDefaultSubobject<USceneComponent>("ItemOffsetSceneComponent");
	ItemOffsetSceneComponent->SetupAttachment(SceneRoot);

	// 무엇을 넣어야 하는지 보여주는 아이콘.
	// 콜리전을 끄지 않으면 F키 오버랩 후보에 위젯 컴포넌트까지 걸릴 수 있다.
	GuideIconWidget = CreateDefaultSubobject<UWidgetComponent>("GuideIconWidget");
	GuideIconWidget->SetupAttachment(SceneRoot);
	GuideIconWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMeropiaCookingStoveActor::BeginPlay()
{
	Super::BeginPlay();

	// 아이콘은 로컬 시각 요소다. HasAuthority()로 가드하면 클라이언트에서 빈 아이콘이 남는다.
	RefreshGuideIcon();
	UpdateGuideIconVisibility();
}

bool AMeropiaCookingStoveActor::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!IsValid(Interactor))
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
	case EMeropiaCookingStoveState::Empty:
		{
			// UI창 열기
			/*AActor* HeldActor = HeldItemComponent->GetHeldItem();
			if (!IsValid(HeldActor))
			{
				APawn* InteractorPawn = Cast<APawn>(Interactor);
				AMeropiaCookingPlayerController* CookingController = IsValid(InteractorPawn) ? Cast<AMeropiaCookingPlayerController>(InteractorPawn->GetController()) : nullptr;
				if (!IsValid(CookingController))
				{
					return false;
				}

				if (CookingController->IsCookingIngredientSelectionOpen())
				{
					CookingController->CloseCookingIngredientSelection();
					return true;
				}

				CookingController->OpenCookingIngredientSelection(this, ChoppedIngredientTag, 
					NSLOCTEXT(
						"MeropiaCooking",
						"StoveIngredientSelectionTitle",
						"조리할 재료"));
				return true;
			}*/

			// 손에 있는 재료 놓기 -> 단일 재료로 음식 제작
			AActor* PlacedActor = HeldItemComponent->TryPutDown(GetActorTransform());
			if (TryAcceptCookingIngredient(PlacedActor))
			{
				return true;
			}

			HeldItemComponent->TryPickUp(PlacedActor);
			return false;
		}
	case EMeropiaCookingStoveState::Cooking:
		return false;
	case EMeropiaCookingStoveState::Done:
		{
			if (HeldItemComponent->IsHolding() || !HeldItemComponent->TryPickUp(CookingItemActor))
			{
				return false;
			}
			CookingItemActor = nullptr;
			SetState(EMeropiaCookingStoveState::Empty);
			return true;
		}
	case EMeropiaCookingStoveState::Failed:
		{
			if (!IsValid(CookingItemActor))
			{
				SetState(EMeropiaCookingStoveState::Empty);
				return false;
			}

			if (TryReplaceWithCookedItem())
			{
				SetState(EMeropiaCookingStoveState::Done);
				return true;
			}

			if (HeldItemComponent->IsHolding() || !HeldItemComponent->TryPickUp(CookingItemActor))
			{
				return false;
			}

			CookingItemActor = nullptr;
			SetState(EMeropiaCookingStoveState::Empty);
			return true;
		}
	}

	return false;
}

bool AMeropiaCookingStoveActor::CanAcceptItemType(
	const FGameplayTag ItemType) const
{
	return State == EMeropiaCookingStoveState::Empty
		&& ItemType.IsValid()
		&& (!ChoppedIngredientTag.IsValid()
			|| ItemType.MatchesTag(ChoppedIngredientTag));
}

bool AMeropiaCookingStoveActor::IsIngredientReady(const AActor* ItemActor) const
{
	const AMetropiaItemActor* MetropiaItemActor = Cast<AMetropiaItemActor>(ItemActor);
	if (!IsValid(MetropiaItemActor) || !IsValid(MetropiaItemActor->GetItemComponent()))
	{
		return false;
	}

	return CanAcceptItemType(
		MetropiaItemActor->GetItemComponent()->GetItemManifest().GetItemType());
}

bool AMeropiaCookingStoveActor::TryAcceptCookingIngredient(AActor* ItemActor)
{
	AMeropiaCookingItemActor* CookingItem = Cast<AMeropiaCookingItemActor>(ItemActor);
	if (!IsValid(CookingItem) || !IsIngredientReady(CookingItem))
	{
		return false;
	}

	if (!ItemOffsetSceneComponent)
	{
		return false;
	}
	
	if (!TryStartCooking(CookingItem))
	{
		return false;
	}
	
	CookingItem->SetPhysicsEnabled(true, false);
	CookingItem->AttachToComponent(ItemOffsetSceneComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	
	// CookingItem->SetActorLocation(GetActorLocation() + ItemOffsetArrow->GetRelativeLocation());
	
	GetWorldTimerManager().SetTimer(
		CookTimerHandle,
		this,
		&ThisClass::FinishCooking,
		CookDurationSeconds,
		false);
	return true;
}

bool AMeropiaCookingStoveActor::TryReceiveItem_Implementation(
	AActor* ItemActor)
{
	return TryAcceptCookingIngredient(ItemActor);
}

bool AMeropiaCookingStoveActor::TryStartCooking(AActor* ItemActor)
{
	if (!HasAuthority() || State != EMeropiaCookingStoveState::Empty || !IsValid(ItemActor))
	{
		return false;
	}

	CookingItemActor = ItemActor;
	SetState(EMeropiaCookingStoveState::Cooking);

	UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_StoveStart, FVector::ZeroVector);
	return true;
}

void AMeropiaCookingStoveActor::FinishCooking()
{
	if (!HasAuthority() || State != EMeropiaCookingStoveState::Cooking)
	{
		return;
	}

	UMetropiaSoundFunctionLibrary::PlaySFX(this, MetropiaCookingSoundIds::SFX_StoveDone, FVector::ZeroVector);

	// TODO(미니게임 훅): 여기서 QTE 등 추가 미니게임을 끼워넣어 결과 클래스를 선택할 수 있다.
	if (TryReplaceWithCookedItem())
	{
		SetState(EMeropiaCookingStoveState::Done);
	}
	else if (!IsValid(CookingItemActor))
	{
		SetState(EMeropiaCookingStoveState::Empty);
	}
	else
	{
		SetState(EMeropiaCookingStoveState::Failed);
	}
}

bool AMeropiaCookingStoveActor::TryReplaceWithCookedItem()
{
	AMeropiaCookingItemActor* OriginalItem = Cast<AMeropiaCookingItemActor>(CookingItemActor);
	UClass* ReplacementClass = IsValid(OriginalItem) ? OriginalItem->CookedItemActorClass.Get() : nullptr;

	if (!HasAuthority())
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingStoveActor::TryReplaceWithCookedItem requires authority. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	if (!IsValid(OriginalItem))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingStoveActor::TryReplaceWithCookedItem has no valid original item. Item=%s Class=%s"),
			*GetNameSafe(CookingItemActor), *GetNameSafe(ReplacementClass));
		return false;
	}

	if (!ReplacementClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingStoveActor::TryReplaceWithCookedItem CookedItemActorClass is not set. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingStoveActor::TryReplaceWithCookedItem has no valid world. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMeropiaCookingItemActor* ReplacementItem = World->SpawnActor<AMeropiaCookingItemActor>(
		ReplacementClass,
		OriginalItem->GetActorTransform(),
		SpawnParameters);
	if (!IsValid(ReplacementItem))
	{
		UE_LOG(LogTemp, Warning, TEXT("AMeropiaCookingStoveActor::TryReplaceWithCookedItem failed to spawn replacement. Item=%s Class=%s"),
			*GetNameSafe(OriginalItem), *GetNameSafe(ReplacementClass));
		return false;
	}

	ReplacementItem->SetPhysicsEnabled(true, false);
	CookingItemActor = ReplacementItem;
	OriginalItem->Destroy();
	return true;
}

float AMeropiaCookingStoveActor::ComputeCookProgressRatio(const float ElapsedSeconds, const float DurationSeconds) const
{
	if (DurationSeconds <= 0.f || ElapsedSeconds < 0.f)
	{
		return 0.f;
	}

	return FMath::Clamp(ElapsedSeconds / DurationSeconds, 0.f, 1.f);
}

float AMeropiaCookingStoveActor::GetCookingProgressRatio_Implementation() const
{
	const UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return 0.f;
	}

	// TryStartCooking()을 직접 호출한 경로에서는 타이머가 예약되지 않아 -1이 온다.
	// 정상 경로이므로 로그를 남기지 않고 0으로 처리한다.
	return ComputeCookProgressRatio(
		World->GetTimerManager().GetTimerElapsed(CookTimerHandle),
		CookDurationSeconds);
}

bool AMeropiaCookingStoveActor::IsCookingProgressActive_Implementation() const
{
	return State == EMeropiaCookingStoveState::Cooking;
}

EMeropiaStoveEffectAction AMeropiaCookingStoveActor::ComputeStateEffectAction(
	const EMeropiaCookingStoveState OldState, const EMeropiaCookingStoveState NewState)
{
	if (OldState == NewState)
	{
		return EMeropiaStoveEffectAction::None;
	}

	if (NewState == EMeropiaCookingStoveState::Cooking)
	{
		return EMeropiaStoveEffectAction::StartSteam;
	}

	if (NewState == EMeropiaCookingStoveState::Done)
	{
		return EMeropiaStoveEffectAction::StopSteamAndFinish;
	}

	return EMeropiaStoveEffectAction::StopSteam;
}

void AMeropiaCookingStoveActor::SetState(const EMeropiaCookingStoveState NewState)
{
	const EMeropiaCookingStoveState OldState = State;
	State = NewState;
	UpdateGuideIconVisibility();

	switch (ComputeStateEffectAction(OldState, NewState))
	{
	case EMeropiaStoveEffectAction::StartSteam:
		StartSteam();
		break;

	case EMeropiaStoveEffectAction::StopSteam:
		StopSteam();
		break;

	case EMeropiaStoveEffectAction::StopSteamAndFinish:
		StopSteam();
		SpawnFinishEffect();
		break;

	case EMeropiaStoveEffectAction::None:
	default:
		break;
	}
}

void AMeropiaCookingStoveActor::StartSteam()
{
	// 이전 김이 남아 있으면 먼저 정리한다. 두 개가 겹치면 밀도가 두 배가 된다.
	StopSteam();

	// 태그가 비어 있으면 서브시스템이 경고 로그를 남긴다(MetropiaNiagaraSubsystem.cpp:128).
	// MetropiaFootstepDustComponent와 달리 GetNiagaraEntry로 미리 거르지 않는다. 그쪽은
	// 걷는 동안 보폭마다 반복 호출돼 경고가 매 프레임 쏟아지지만, 여기는 조리 시작 시
	// 한 번만 호출되므로 경고 한 줄이 소음이 아니라 유용한 진단이다. 두 코드를 나중에
	// "통일"하지 말 것 — 호출 빈도가 다르므로 의도적으로 다르게 남겨둔다.
	if (!SteamNiagaraTag.IsValid() || !IsValid(SceneRoot))
	{
		return;
	}

	SteamComponent = UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAttached(
		this,
		SteamNiagaraTag,
		SceneRoot,
		NAME_None,
		EffectPositionOffset,
		FRotator::ZeroRotator,
		FVector(1.f),
		EAttachLocation::KeepRelativeOffset,
		/*bAllowPooling=*/false); // StopSteam이 DestroyComponent까지 하는 루프 이펙트다.
}

void AMeropiaCookingStoveActor::StopSteam()
{
	if (!IsValid(SteamComponent))
	{
		SteamComponent = nullptr;
		return;
	}

	// 루프 이펙트라 bAutoDestroy가 false다. 직접 정리하지 않으면 남는다.
	SteamComponent->Deactivate();
	SteamComponent->DestroyComponent();
	SteamComponent = nullptr;
}

void AMeropiaCookingStoveActor::SpawnFinishEffect() const
{
	// StartSteam과 같은 이유로 GetNiagaraEntry 사전 점검을 두지 않는다. 완성은 조리당 한 번뿐이다.
	if (!FinishNiagaraTag.IsValid())
	{
		return;
	}

	UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(
		this, FinishNiagaraTag, GetActorLocation() + EffectPositionOffset);
}

void AMeropiaCookingStoveActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopSteam();
	Super::EndPlay(EndPlayReason);
}

/**
 * @brief GuideItemActorClass의 인벤토리 아이콘을 GuideIconWidget에 반영한다.
 * @details 아이콘을 실제로 설정했으면 true를 반환한다. BeginPlay가 호출하며,
 *          런타임에 GuideItemActorClass를 바꿨을 때 BP에서도 호출할 수 있다.
 */
bool AMeropiaCookingStoveActor::RefreshGuideIcon()
{
	if (!IsValid(GuideIconWidget))
	{
		return false;
	}

	UTexture2D* Icon = UMetropiaBlueprintFunctionLibrary::FindCatalogIconFromActorClass(GuideItemActorClass);
	if (!Icon)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingStoveActor::RefreshGuideIcon found no icon fragment. Class=%s Actor=%s"),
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
			TEXT("AMeropiaCookingStoveActor::RefreshGuideIcon could not resolve a UWorldIconWidget. "
				"Set GuideIconWidget's WidgetClass to a UWorldIconWidget based WBP. Actor=%s"),
			*GetNameSafe(this));
		return false;
	}

	IconWidget->SetIcon(Icon);
	return true;
}

void AMeropiaCookingStoveActor::UpdateGuideIconVisibility()
{
	if (IsValid(GuideIconWidget))
	{
		GuideIconWidget->SetVisibility(State != EMeropiaCookingStoveState::Empty);
	}
}
