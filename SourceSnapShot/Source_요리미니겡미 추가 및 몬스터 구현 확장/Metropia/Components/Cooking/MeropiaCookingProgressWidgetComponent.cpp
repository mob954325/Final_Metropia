#include "MeropiaCookingProgressWidgetComponent.h"

#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Metropia/Interface/MeropiaCookingProgressProviderInterface.h"
#include "Metropia/UI/Common/GuageBar/MetropiaGuageBar.h"

UMeropiaCookingProgressWidgetComponent::UMeropiaCookingProgressWidgetComponent()
{
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawSize(FVector2D(120.f, 16.f));
	SetRelativeLocation(FVector(0.f, 0.f, 80.f));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetVisibility(false);

	static ConstructorHelpers::FClassFinder<UUserWidget> GuageBarClassFinder(GuageBarWidgetPath);
	if (GuageBarClassFinder.Succeeded())
	{
		SetWidgetClass(GuageBarClassFinder.Class);
	}
}

void UMeropiaCookingProgressWidgetComponent::BeginPlay()
{
	Super::BeginPlay();

	const AActor* Owner = GetOwner();
	if (!IsValid(Owner) || !Owner->Implements<UMeropiaCookingProgressProviderInterface>())
	{
		UE_LOG(LogTemp, Warning, TEXT("UMeropiaCookingProgressWidgetComponent requires an owner implementing IMeropiaCookingProgressProviderInterface. Owner=%s"),
			*GetNameSafe(Owner));
		return;
	}

	if (!GetWidgetClass())
	{
		UE_LOG(LogTemp, Warning, TEXT("UMeropiaCookingProgressWidgetComponent has no widget class. Owner=%s Path=%s"),
			*GetNameSafe(Owner), GuageBarWidgetPath);
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	// SetTimer는 rate가 0 이하면 타이머를 설정하는 대신 클리어해버리므로,
	// 헤더의 ClampMin은 에디터 입력만 막고 코드/설정 경로의 0을 막지 못해 하한을 강제한다.
	World->GetTimerManager().SetTimer(
		RefreshTimerHandle,
		this,
		&ThisClass::RefreshProgress,
		FMath::Max(RefreshIntervalSeconds, 0.01f),
		true);
}

void UMeropiaCookingProgressWidgetComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimerHandle);
	}

	CachedGuageBar = nullptr;
	bGuageBarResolveFailed = false;

	Super::EndPlay(EndPlayReason);
}

void UMeropiaCookingProgressWidgetComponent::RefreshProgress()
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner) || !Owner->Implements<UMeropiaCookingProgressProviderInterface>())
	{
		return;
	}
	
	const bool bActive = IsProgressActive(Owner);
	SetVisibility(bActive);
	
	if (!bActive)
	{
		return;
	}

	UMetropiaGuageBar* GuageBar = ResolveGuageBar();
	if (!IsValid(GuageBar))
	{
		return;
	}

	GuageBar->SetValue(bActive ? GetProgressRatio(Owner) : 0.f);
}

UMetropiaGuageBar* UMeropiaCookingProgressWidgetComponent::ResolveGuageBar()
{
	if (IsValid(CachedGuageBar))
	{
		return CachedGuageBar;
	}

	if (bGuageBarResolveFailed)
	{
		return nullptr;
	}

	if (!GetUserWidgetObject())
	{
		InitWidget();
	}

	CachedGuageBar = Cast<UMetropiaGuageBar>(GetUserWidgetObject());
	if (!IsValid(CachedGuageBar))
	{
		bGuageBarResolveFailed = true;
		UE_LOG(LogTemp, Warning, TEXT("UMeropiaCookingProgressWidgetComponent could not resolve a UMetropiaGuageBar. Owner=%s Widget=%s"),
			*GetNameSafe(GetOwner()), *GetNameSafe(GetUserWidgetObject()));
		return nullptr;
	}

	return CachedGuageBar;
}

bool UMeropiaCookingProgressWidgetComponent::IsProgressActive(AActor* Owner)
{
	if (void* NativeAddress = Owner->GetNativeInterfaceAddress(UMeropiaCookingProgressProviderInterface::StaticClass()))
	{
		return static_cast<IMeropiaCookingProgressProviderInterface*>(NativeAddress)->IsCookingProgressActive_Implementation();
	}
	return IMeropiaCookingProgressProviderInterface::Execute_IsCookingProgressActive(Owner);
}

float UMeropiaCookingProgressWidgetComponent::GetProgressRatio(AActor* Owner)
{
	if (void* NativeAddress = Owner->GetNativeInterfaceAddress(UMeropiaCookingProgressProviderInterface::StaticClass()))
	{
		return static_cast<IMeropiaCookingProgressProviderInterface*>(NativeAddress)->GetCookingProgressRatio_Implementation();
	}
	return IMeropiaCookingProgressProviderInterface::Execute_GetCookingProgressRatio(Owner);
}