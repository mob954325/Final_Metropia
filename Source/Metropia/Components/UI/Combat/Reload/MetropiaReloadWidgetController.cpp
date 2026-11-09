/*
* [261105] HUD 대신 컨트롤러 소유 크로스헤어 커서에 장전 연출 연결
* @date 2026-11-05
* [260812] 장전 위젯 컨트롤러 컴포넌트 작성: State.Reloading 태그 구독
* [260812] 장전 시작/종료에 맞춘 조준선 아트 교체와 복원 추가
* [260812] 남은 시간 비율(1→0) 계산을 이 컨트롤러가 직접 하도록 추가
* [260812] 장전 위젯 트리의 ThrottleBar를 찾아 틱별로 SetProgress 반영
*/

#include "MetropiaReloadWidgetController.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/AbilitySystem/Ability/MetropiaReloadAbility.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/UI/Battle/Crosshair/MetropiaCrosshairWidget.h"
#include "Metropia/UI/Common/ThrottleBar/MetropiaThrottleBarWidget.h"

namespace MetropiaReloadWidgetController
{
	// 장전 위젯 트리에서 찾을 스로틀바 위젯 이름. WBP_Crosshair_Reload의 자식 이름과 같아야 한다
	const FName ThrottleBarWidgetName(TEXT("ThrottleBar"));
}

// Sets default values for this component's properties
UMetropiaReloadWidgetController::UMetropiaReloadWidgetController()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

float UMetropiaReloadWidgetController::CalculateRemainingRatio(const float Duration, const float ElapsedTime)
{
	// 진행 정보가 아직 없으면 게이지를 비우지 않고 가득 찬 상태로 둔다.
	if (Duration <= 0.0f)
	{
		return 1.0f;
	}

	return FMath::Clamp(1.0f - ElapsedTime / Duration, 0.0f, 1.0f);
}

// Called when the game starts
void UMetropiaReloadWidgetController::BeginPlay()
{
	Super::BeginPlay();

	// UI 전용이므로 로컬 컨트롤러에서만 동작한다. 서버가 들고 있는 원격 클라이언트의 컨트롤러에서는 아무것도 구독하지 않는다.
	const APlayerController* PlayerController = GetOwningPlayerController();
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return;
	}

	BindPossessedPawnChanged();
}

void UMetropiaReloadWidgetController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 장전 중 컴포넌트가 죽어도 조준선이 장전 아트로 굳지 않게 먼저 되돌린다.
	EndReloadDisplay();

	UnregisterReloadTagEvent();

	if (APlayerController* PlayerController = BoundPawnChangeController.Get())
	{
		PlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::HandlePossessedPawnChanged);
	}
	BoundPawnChangeController.Reset();

	Super::EndPlay(EndPlayReason);
}

void UMetropiaReloadWidgetController::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	UpdateThrottleBar();
}

APlayerController* UMetropiaReloadWidgetController::GetOwningPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}

void UMetropiaReloadWidgetController::BindPossessedPawnChanged()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (!IsValid(PlayerController))
	{
		return;
	}

	PlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::HandlePossessedPawnChanged);
	BoundPawnChangeController = PlayerController;

	// BeginPlay 시점에 이미 폰이 빙의돼 있으면 델리게이트가 소급 발동하지 않으므로 최초 1회 직접 구독한다.
	RefreshReloadSubscription();
}

void UMetropiaReloadWidgetController::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	RefreshReloadSubscription();
}

void UMetropiaReloadWidgetController::RefreshReloadSubscription()
{
	const APlayerController* PlayerController = GetOwningPlayerController();
	APawn* OwnedPawn = IsValid(PlayerController) ? PlayerController->GetPawn() : nullptr;
	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnedPawn);

	// 이미 이 ASC에 구독 중이면(둘 다 null인 경우 포함) 아무것도 하지 않는다.
	// IsValid만 보면 폰이 교체돼도 이전 ASC가 아직 살아있는 동안 재구독을 놓친다.
	if (AbilitySystemComponent == ReloadTagAbilitySystemComponent.Get())
	{
		return;
	}

	UnregisterReloadTagEvent();

	if (!IsValid(AbilitySystemComponent))
	{
		return;
	}

	ReloadTagDelegateHandle = AbilitySystemComponent->RegisterGameplayTagEvent(
		FMetropiaGameplayTags::Get().State_Reloading,
		EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::OnReloadingTagChanged);
	ReloadTagAbilitySystemComponent = AbilitySystemComponent;
}

void UMetropiaReloadWidgetController::UnregisterReloadTagEvent()
{
	if (UAbilitySystemComponent* AbilitySystemComponent = ReloadTagAbilitySystemComponent.Get())
	{
		AbilitySystemComponent->UnregisterGameplayTagEvent(
			ReloadTagDelegateHandle,
			FMetropiaGameplayTags::Get().State_Reloading,
			EGameplayTagEventType::NewOrRemoved);
	}

	ReloadTagAbilitySystemComponent.Reset();
	ReloadTagDelegateHandle.Reset();
}

void UMetropiaReloadWidgetController::OnReloadingTagChanged(const FGameplayTag Tag, const int32 NewCount)
{
	if (NewCount > 0)
	{
		BeginReloadDisplay();
	}
	else
	{
		EndReloadDisplay();
	}
}

UMetropiaCrosshairWidget* UMetropiaReloadWidgetController::GetCrosshairWidget()
{
	const AMetropiaPlayerController* PlayerController = Cast<AMetropiaPlayerController>(GetOwningPlayerController());
	return IsValid(PlayerController) ? PlayerController->GetBattleCrosshairCursor() : nullptr;
}

void UMetropiaReloadWidgetController::BeginReloadDisplay()
{
	if (bDisplayActive)
	{
		return;
	}

	if (!ReloadWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ReloadWidgetController] ReloadWidgetClass가 비어 있다. BP_CombatPlayerController에서 지정해야 한다."));
		return;
	}

	UMetropiaCrosshairWidget* CrosshairWidget = GetCrosshairWidget();
	if (!IsValid(CrosshairWidget))
	{
		return;
	}

	// 이전 아트를 따로 기억하지 않는다. 오버라이드를 풀면 조준선이 무기 Fragment/기본 아트를 다시 계산한다.
	CrosshairWidget->SetArtWidgetOverrideClass(ReloadWidgetClass);
	bDisplayActive = true;

	// 조준선이 방금 CreateWidget으로 만든 위젯이라 위젯 트리가 이미 채워져 있다. 바로 찾아도 된다.
	ActiveThrottleBar = FindThrottleBar(CrosshairWidget->GetCurrentArtWidget());
	if (!ActiveThrottleBar.IsValid())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[ReloadWidgetController] 장전 위젯에서 UMetropiaThrottleBarWidget '%s'를 찾지 못했다. 게이지가 돌지 않는다."),
			*MetropiaReloadWidgetController::ThrottleBarWidgetName.ToString());
		return;
	}

	CachedReloadAbility = FindReloadAbility();
	if (!CachedReloadAbility.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[ReloadWidgetController] 폰 ASC에서 UMetropiaReloadAbility를 찾지 못했다. 게이지가 돌지 않는다."));
		return;
	}

	// 첫 값은 타이머를 기다리지 않고 즉시 반영한다. 이 시점엔 어빌리티의 Duration이 아직 0이라
	// CalculateRemainingRatio가 1.0(가득 참)을 돌려준다
	UpdateThrottleBar();

	SetComponentTickEnabled(true);
}

void UMetropiaReloadWidgetController::EndReloadDisplay()
{
	if (!bDisplayActive)
	{
		return;
	}

	bDisplayActive = false;

	SetComponentTickEnabled(false);
	
	ActiveThrottleBar.Reset();
	CachedReloadAbility.Reset();

	if (UMetropiaCrosshairWidget* CrosshairWidget = GetCrosshairWidget())
	{
		CrosshairWidget->SetArtWidgetOverrideClass(nullptr);
	}
}

UMetropiaReloadAbility* UMetropiaReloadWidgetController::FindReloadAbility() const
{
	// 태그를 구독할 때 이미 해석해 둔 ASC를 그대로 쓴다. 폰에서 다시 찾을 필요가 없다.
	const UAbilitySystemComponent* AbilitySystemComponent = ReloadTagAbilitySystemComponent.Get();
	if (!IsValid(AbilitySystemComponent))
	{
		return nullptr;
	}

	// 장전 어빌리티는 한 종류만 부여되므로 첫 인스턴스를 그대로 쓴다.
	// InstancingPolicy가 InstancedPerActor라 GetPrimaryInstance()가 유효하다.
	for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (UMetropiaReloadAbility* ReloadAbility = Cast<UMetropiaReloadAbility>(Spec.GetPrimaryInstance()))
		{
			return ReloadAbility;
		}
	}

	return nullptr;
}

UMetropiaThrottleBarWidget* UMetropiaReloadWidgetController::FindThrottleBar(UUserWidget* ReloadWidget)
{
	if (!IsValid(ReloadWidget))
	{
		return nullptr;
	}
	
	// WBP_Crosshair_Reload의 트리에 ThrottleBar가 직접 놓여 있으므로 충분하다.
	return Cast<UMetropiaThrottleBarWidget>(ReloadWidget->GetWidgetFromName(MetropiaReloadWidgetController::ThrottleBarWidgetName));
}

void UMetropiaReloadWidgetController::UpdateThrottleBar()
{
	UMetropiaThrottleBarWidget* ThrottleBar = ActiveThrottleBar.Get();
	const UMetropiaReloadAbility* ReloadAbility = CachedReloadAbility.Get();
	const UWorld* World = GetWorld();
	if (!IsValid(ThrottleBar) || !IsValid(ReloadAbility) || !IsValid(World))
	{
		return;
	}

	// 어빌리티는 사실(길이, 시작 시각)만 준다. 남은 비율로 바꾸는 것은 이 컨트롤러의 몫이다.
	const float ElapsedTime = World->GetTimeSeconds() - ReloadAbility->GetReloadProcessStartTime();
	ThrottleBar->SetProgress(CalculateRemainingRatio(ReloadAbility->GetReloadProcessDuration(), ElapsedTime));
}
