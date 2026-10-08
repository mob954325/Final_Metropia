/*
* [261002] 결과 위젯 생성 직후 성공/실패를 넘겨 맵별 탐험 경로 영상을 재생하도록 연결
* [261002] BP_Exit처럼 위젯을 직접 만드는 경로에서도 재생되도록 초기화 람다를 제거하고, 위젯이 스스로 종류를 판별하는 IsSuccessResultWidget 추가
* @date 2026-10-02
* [260929] CombatSystemController 구현을 CombatDeathEffectController로 이전
* @date 2026-09-29
* [260929] 사망 연출 ticker에서 흑백 강도를 1까지 보간하고 해제 시 복원
* [260929] 사망 터널비전에 MPC_Vision.Radius 보간 추가, 두 반경 모두 현재보다 넓히지 않음
* [260929] 사망 연출 중 FOV와 같은 보간 비율로 MPC_Vision.InnerRadius를 보간(터널비전)
* [260929] 사망 연출 중 FOV와 같은 보간 비율로 카메라 방향을 캐릭터로 회전
* [260929] ShowBattleResult를 성공/실패로 분기, 사망 연출 완료 시 실패 결과 표시
* [260929] 결과 위젯 생성 실패 메시지를 PrintStringWithClass로 출력
* [260929] 생성자 클래스 탐색 제거, 결과 위젯은 BP 기본값에서 지정
* @date 2026-09-29
* [260928] 사망 연출의 전역 시간 배율 감속 및 복구 구현
* [260928] 감속 완료 시 전투 결과 위젯을 GameHUDStack에 추가
* [260928] 사망 카메라 FOV 보간과 정지 후 대기 시간 추가
* @date 2026-09-28
*/

#include "CombatDeathEffectController.h"

#include "Camera/PlayerCameraManager.h"
#include "CommonActivatableWidget.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Components/Combat/DeathCameraModifier.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/UI/HUD/MetropiaHUD.h"
#include "Metropia/UI/Overlay/BaseWidget.h"
#include "Metropia/Vision/MetropiaVisionVignetteComponent.h"
#include "Metropia/Vision/MetropiaDeathGrayscaleComponent.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

UCombatDeathEffectController::UCombatDeathEffectController()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(true);
}

void UCombatDeathEffectController::StartDeathSlowdown()
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	if (!IsValid(Owner) || !Owner->HasAuthority() || !IsValid(WorldSettings) || bDeathSlowdownActive)
	{
		return;
	}

	InitialGlobalTimeDilation = WorldSettings->TimeDilation;
	SavedMinGlobalTimeDilation = WorldSettings->MinGlobalTimeDilation;
	StartRealTimeSeconds = World->GetRealTimeSeconds();
	bDeathSlowdownActive = true;

	// 엔진 기본 최소값(0.0001)은 0을 막으므로 이 연출 동안만 0을 허용한다.
	WorldSettings->MinGlobalTimeDilation = 0.f;
	ClientBeginDeathPresentation(DeathSlowdownDuration, ResultDelayAfterStop, DeathZoomTargetFOV,
		DeathTunnelVisionInnerRadius, DeathTunnelVisionRadius);
	if (DeathSlowdownDuration <= KINDA_SMALL_NUMBER)
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 0.f);
		return;
	}

	SetComponentTickEnabled(true);
}

void UCombatDeathEffectController::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UWorld* World = GetWorld();
	if (!bDeathSlowdownActive || !World)
	{
		return;
	}

	// 게임 DeltaTime은 감속과 함께 줄어든다. 실제 경과 시간으로 전환 길이를 고정한다.
	const float Alpha = FMath::Clamp(
		(World->GetRealTimeSeconds() - StartRealTimeSeconds) / DeathSlowdownDuration, 0.f, 1.f);
	const float SmoothAlpha = Alpha * Alpha * (3.f - 2.f * Alpha);
	const float TimeDilation = FMath::Lerp(InitialGlobalTimeDilation, 0.f, SmoothAlpha);
	UGameplayStatics::SetGlobalTimeDilation(this, Alpha >= 1.f ? 0.f : TimeDilation);

	if (Alpha >= 1.f)
	{
		SetComponentTickEnabled(false);
	}
}

void UCombatDeathEffectController::ClientBeginDeathPresentation_Implementation(
	float InSlowdownDuration, float InResultDelayAfterStop, float InTargetFOV, float InTargetInnerRadius,
	float InTargetRadius)
{
	BeginDeathPresentation(InSlowdownDuration, InResultDelayAfterStop, InTargetFOV, InTargetInnerRadius,
		InTargetRadius);
}

void UCombatDeathEffectController::BeginDeathPresentation(
	float InSlowdownDuration, float InResultDelayAfterStop, float InTargetFOV, float InTargetInnerRadius,
	float InTargetRadius)
{
	APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return;
	}

	StopDeathPresentation();
	PresentationSlowdownDuration = FMath::Max(0.f, InSlowdownDuration);
	PresentationResultDelayAfterStop = FMath::Max(0.f, InResultDelayAfterStop);
	PresentationStartRealTimeSeconds = FPlatformTime::Seconds();
	PresentationStopRealTimeSeconds = -1.0;
	APawn* Pawn = PlayerController->GetPawn();

	DeathCameraManager = PlayerController->PlayerCameraManager;
	if (APlayerCameraManager* CameraManager = DeathCameraManager.Get())
	{
		PresentationInitialFOV = CameraManager->GetFOVAngle();
		PresentationTargetFOV = FMath::Min(PresentationInitialFOV, FMath::Clamp(InTargetFOV, 5.f, 170.f));
		CameraManager->SetFOV(PresentationInitialFOV);

		DeathCameraModifier = Cast<UDeathCameraModifier>(
			CameraManager->AddNewCameraModifier(UDeathCameraModifier::StaticClass()));
		if (UDeathCameraModifier* Modifier = DeathCameraModifier.Get())
		{
			Modifier->SetFocusActor(Pawn);
			Modifier->SetFocusAlpha(0.f);
		}
	}

	// 비네트 컴포넌트가 매 틱 InnerRadius를 쓰므로 MPC를 직접 바꾸지 않고 덮어쓰기 값을 넘긴다.
	DeathVisionVignette = IsValid(Pawn) ? Pawn->FindComponentByClass<UMetropiaVisionVignetteComponent>() : nullptr;
	if (UMetropiaVisionVignetteComponent* VisionVignette = DeathVisionVignette.Get())
	{
		PresentationInitialInnerRadius = VisionVignette->CloseRangeAlwaysVisibleRadius;
		PresentationInitialRadius = VisionVignette->GetRadius();
		// FOV와 같이 현재보다 넓히지 않는다.
		PresentationTargetInnerRadius = FMath::Clamp(InTargetInnerRadius, 0.f, PresentationInitialInnerRadius);
		PresentationTargetRadius = FMath::Clamp(InTargetRadius, 0.f, PresentationInitialRadius);
		VisionVignette->SetInnerRadiusOverride(PresentationInitialInnerRadius);
		VisionVignette->SetRadiusOverride(PresentationInitialRadius);
	}

	DeathGrayscale = IsValid(Pawn) ? Pawn->FindComponentByClass<UMetropiaDeathGrayscaleComponent>() : nullptr;
	if (UMetropiaDeathGrayscaleComponent* Grayscale = DeathGrayscale.Get())
	{
		PresentationInitialGrayscaleIntensity = Grayscale->GetIntensity();
	}

	// CoreTicker는 게임 시간 배율이 0이 되어도 실제 프레임 시간으로 진행한다.
	PresentationTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &ThisClass::TickDeathPresentation));
}

bool UCombatDeathEffectController::TickDeathPresentation(float DeltaTime)
{
	const double ElapsedSeconds = FPlatformTime::Seconds() - PresentationStartRealTimeSeconds;
	const float Alpha = PresentationSlowdownDuration <= KINDA_SMALL_NUMBER
		? 1.f
		: FMath::Clamp(static_cast<float>(ElapsedSeconds / PresentationSlowdownDuration), 0.f, 1.f);
	const float SmoothAlpha = Alpha * Alpha * (3.f - 2.f * Alpha);
	if (APlayerCameraManager* CameraManager = DeathCameraManager.Get())
	{
		CameraManager->SetFOV(FMath::Lerp(PresentationInitialFOV, PresentationTargetFOV, SmoothAlpha));
	}
	if (UDeathCameraModifier* Modifier = DeathCameraModifier.Get())
	{
		Modifier->SetFocusAlpha(SmoothAlpha);
	}
	if (UMetropiaVisionVignetteComponent* VisionVignette = DeathVisionVignette.Get())
	{
		VisionVignette->SetInnerRadiusOverride(
			FMath::Lerp(PresentationInitialInnerRadius, PresentationTargetInnerRadius, SmoothAlpha));
		VisionVignette->SetRadiusOverride(
			FMath::Lerp(PresentationInitialRadius, PresentationTargetRadius, SmoothAlpha));
	}
	if (UMetropiaDeathGrayscaleComponent* Grayscale = DeathGrayscale.Get())
	{
		Grayscale->SetIntensity(FMath::Lerp(PresentationInitialGrayscaleIntensity, 1.f, SmoothAlpha));
	}

	// 실제 전역 배율이 0이 된 시점부터 결과창 대기를 시작한다.
	if (PresentationStopRealTimeSeconds < 0.0)
	{
		const UWorld* World = GetWorld();
		const AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
		if (!IsValid(WorldSettings) || WorldSettings->TimeDilation > KINDA_SMALL_NUMBER)
		{
			return true;
		}
		PresentationStopRealTimeSeconds = FPlatformTime::Seconds();
	}

	if (Alpha < 1.f ||
		FPlatformTime::Seconds() - PresentationStopRealTimeSeconds < PresentationResultDelayAfterStop)
	{
		return true;
	}

	ShowBattleResult(false);
	PresentationTickerHandle.Reset();
	return false;
}

void UCombatDeathEffectController::ClientResetDeathPresentation_Implementation()
{
	StopDeathPresentation();
}

void UCombatDeathEffectController::StopDeathPresentation()
{
	if (PresentationTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(PresentationTickerHandle);
		PresentationTickerHandle.Reset();
	}

	if (APlayerCameraManager* CameraManager = DeathCameraManager.Get())
	{
		if (UDeathCameraModifier* Modifier = DeathCameraModifier.Get())
		{
			CameraManager->RemoveCameraModifier(Modifier);
		}
		CameraManager->UnlockFOV();
	}
	DeathCameraModifier.Reset();
	DeathCameraManager.Reset();

	if (UMetropiaVisionVignetteComponent* VisionVignette = DeathVisionVignette.Get())
	{
		VisionVignette->ClearInnerRadiusOverride();
		VisionVignette->ClearRadiusOverride();
	}
	DeathVisionVignette.Reset();

	if (UMetropiaDeathGrayscaleComponent* Grayscale = DeathGrayscale.Get())
	{
		Grayscale->SetIntensity(PresentationInitialGrayscaleIntensity);
	}
	DeathGrayscale.Reset();
}

void UCombatDeathEffectController::ShowBattleResult(bool bSuccess)
{
	APlayerController* PlayerController = Cast<APlayerController>(GetOwner());
	if (!IsValid(PlayerController) || !PlayerController->IsLocalController())
	{
		return;
	}

	const TSubclassOf<UCommonActivatableWidget> ResultWidgetClass =
		bSuccess ? BattleSuccessResultWidgetClass : BattleFailResultWidgetClass;
	AMetropiaHUD* HUD = Cast<AMetropiaHUD>(PlayerController->GetHUD());
	UBaseWidget* BaseWidget = IsValid(HUD) ? Cast<UBaseWidget>(HUD->WidgetOverlay) : nullptr;
	UCommonActivatableWidgetStack* GameHUDStack =
		IsValid(BaseWidget) ? BaseWidget->GetGameHUDWidgetStack() : nullptr;
	if (!IsValid(GameHUDStack) || !ResultWidgetClass)
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(
			this, FString::Printf(TEXT("ShowBattleResult failed: GameHUDStack or %s is invalid."),
				bSuccess ? TEXT("BattleSuccessResultWidgetClass") : TEXT("BattleFailResultWidgetClass")));
		return;
	}

	if (UCommonActivatableWidget* ActiveWidget = GameHUDStack->GetActiveWidget())
	{
		if (ActiveWidget->IsA(ResultWidgetClass))
		{
			ActiveWidget->ActivateWidget();
			return;
		}
	}

	GameHUDStack->AddWidget<UCommonActivatableWidget>(ResultWidgetClass);
}

bool UCombatDeathEffectController::IsSuccessResultWidget(const UCommonActivatableWidget* ResultWidget) const
{
	return IsValid(ResultWidget) && BattleSuccessResultWidgetClass && ResultWidget->IsA(BattleSuccessResultWidgetClass);
}

void UCombatDeathEffectController::ResetDeathSlowdown()
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	if (!Owner->HasAuthority())
	{
		ServerResetDeathSlowdown();
		return;
	}

	if (!bDeathSlowdownActive)
	{
		return;
	}

	ClientResetDeathPresentation();
	bDeathSlowdownActive = false;
	SetComponentTickEnabled(false);

	if (UWorld* World = GetWorld())
	{
		if (AWorldSettings* WorldSettings = World->GetWorldSettings())
		{
			UGameplayStatics::SetGlobalTimeDilation(this, InitialGlobalTimeDilation);
			WorldSettings->MinGlobalTimeDilation = SavedMinGlobalTimeDilation;
		}
	}
}

void UCombatDeathEffectController::ServerResetDeathSlowdown_Implementation()
{
	ResetDeathSlowdown();
}

void UCombatDeathEffectController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopDeathPresentation();
	if (bDeathSlowdownActive)
	{
		// Owner가 파괴 중이면 ResetDeathSlowdown의 유효성 검사에 막힐 수 있다.
		bDeathSlowdownActive = false;
		if (UWorld* World = GetWorld())
		{
			if (AWorldSettings* WorldSettings = World->GetWorldSettings())
			{
				UGameplayStatics::SetGlobalTimeDilation(this, InitialGlobalTimeDilation);
				WorldSettings->MinGlobalTimeDilation = SavedMinGlobalTimeDilation;
			}
		}
	}

	Super::EndPlay(EndPlayReason);
}
