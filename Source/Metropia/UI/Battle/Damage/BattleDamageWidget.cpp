#include "BattleDamageWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

const FName UBattleDamageWidget::DamageWidgetComponentName(TEXT("BattleDamageWidgetComponent"));

float UBattleDamageWidget::ComputeSafetyHideDelaySeconds(const float AnimationStartTime, const float AnimationEndTime, const float BufferSeconds)
{
	const float AnimationLength = FMath::Max(AnimationEndTime - AnimationStartTime, 0.f);
	return AnimationLength + BufferSeconds;
}

void UBattleDamageWidget::UpdateDamage(const float Damage)
{
	UpdateDamageStyled(Damage, false);
}

void UBattleDamageWidget::UpdateDamageStyled(const float Damage, const bool bCritical)
{
	SetVisibility(ESlateVisibility::HitTestInvisible);

	if (IsValid(TextBlock_Damage))
	{
		// 위젯을 돌려 쓰므로 원래 글씨를 한 번 저장해 두고, 헤드샷이 아니면 원래대로 되돌린다. ( 261021 : KAN-1025 )
		if (!bDefaultStyleCached)
		{
			DefaultFont = TextBlock_Damage->GetFont();
			DefaultColor = TextBlock_Damage->GetColorAndOpacity();
			bDefaultStyleCached = true;
		}
		FSlateFontInfo Font = DefaultFont;
		if (bCritical)
		{
			Font.Size = FMath::Max(1.f, FMath::RoundToFloat(DefaultFont.Size * CriticalFontScale));
		}
		TextBlock_Damage->SetFont(Font);
		TextBlock_Damage->SetColorAndOpacity(bCritical ? CriticalColor : DefaultColor);
		TextBlock_Damage->SetText(FText::FromString(FString::Printf(TEXT("%.0f"), Damage)));
	}

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(SafetyHideTimerHandle);
	}

	if (IsValid(Animation_DamageAnim))
	{
		UnbindAllFromAnimationFinished(Animation_DamageAnim);
		StopAnimation(Animation_DamageAnim);

		FWidgetAnimationDynamicEvent AnimationFinishedEvent;
		AnimationFinishedEvent.BindDynamic(this, &UBattleDamageWidget::HandleDamageAnimationFinished);
		BindToAnimationFinished(Animation_DamageAnim, AnimationFinishedEvent);

		PlayAnimation(Animation_DamageAnim);

		if (World)
		{
			// Delay assumes PlayAnimation's default 1.0x playback speed; adjust if PlayAnimation's PlaybackSpeed argument changes.
			const float SafetyDelaySeconds = ComputeSafetyHideDelaySeconds(
				Animation_DamageAnim->GetStartTime(),
				Animation_DamageAnim->GetEndTime(),
				SafetyHideBufferSeconds);

			World->GetTimerManager().SetTimer(
				SafetyHideTimerHandle,
				this,
				&UBattleDamageWidget::HideDamageWidget,
				SafetyDelaySeconds,
				false);
		}
	}
}

void UBattleDamageWidget::HandleDamageAnimationFinished()
{
	HideDamageWidget();
}

void UBattleDamageWidget::HideDamageWidget()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SafetyHideTimerHandle);
	}

	SetVisibility(ESlateVisibility::Collapsed);

	UWidgetComponent* DamageWidgetComponent = OwningDamageWidgetComponent.Get();
	if (!IsValid(DamageWidgetComponent))
	{
		DamageWidgetComponent = GetTypedOuter<UWidgetComponent>();
	}

	if (IsValid(DamageWidgetComponent))
	{
		DamageWidgetComponent->SetVisibility(false);
		DamageWidgetComponent->SetHiddenInGame(true);
	}
}

void UBattleDamageWidget::ShowDamageOnActor(AActor* DamagedActor, const float Damage)
{
	ShowDamageOnActor(DamagedActor, Damage, false, FMetropiaDamageNumberSplit());
}

void UBattleDamageWidget::ShowDamageOnActor(AActor* DamagedActor, const float Damage, const bool bCritical, const FMetropiaDamageNumberSplit& Split)
{
	if (!IsValid(DamagedActor) || Damage <= 0.f || DamagedActor->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	// 나누지 않는 무기는 예전처럼 0번 위젯 하나만 쓴다(같은 액터의 다음 숫자가 덮어쓴다).
	if (!Split.IsSplit())
	{
		ShowOneDamageNumber(DamagedActor, 0, Damage, bCritical, FVector::ZeroVector);
		return;
	}

	// 숫자는 매 타격 무작위로 나눈다. 합은 표시 데미지(반올림)와 같다.
	static FRandomStream Random(FPlatformTime::Cycles());
	const TArray<int32> Parts = Split.Split(FMath::RoundToInt(Damage), Random);

	// 화면 가로 방향(카메라 오른쪽)으로 나란히 벌리고 조금씩 흔든다. 간격은 화면 px 기준이라 카메라 거리와 상관없이 같다.
	// 연달아 맞은 묶음(샷건 펠릿)은 한 줄씩 위로 쌓고, 슬롯을 돌려 써서 함께 보이게 한다.
	FVector Right = FVector::RightVector;
	FVector ScreenUp = FVector::UpVector;
	float CmPerPixel = 1.f;
	double Now = 0.0;
	if (const UWorld* World = DamagedActor->GetWorld())
	{
		Now = World->GetTimeSeconds();
		if (const APlayerController* PlayerController = World->GetFirstPlayerController())
		{
			if (PlayerController->PlayerCameraManager)
			{
				const FRotationMatrix CameraAxes(PlayerController->PlayerCameraManager->GetCameraRotation());
				Right = CameraAxes.GetScaledAxis(EAxis::Y);
				ScreenUp = CameraAxes.GetScaledAxis(EAxis::Z);
			}
			// 대상 위치에서 화면 1px이 몇 cm인지 잰다(1080p 기준으로 맞춘다).
			const FVector Anchor = DamagedActor->GetActorLocation();
			FVector2D A, B;
			int32 ViewX = 0, ViewY = 0;
			PlayerController->GetViewportSize(ViewX, ViewY);
			if (ViewY > 0 && PlayerController->ProjectWorldLocationToScreen(Anchor, A) && PlayerController->ProjectWorldLocationToScreen(Anchor + Right * 100.f, B))
			{
				const float PixelsPer100Cm = FVector2D::Distance(A, B) * (1080.f / ViewY);
				if (PixelsPer100Cm > KINDA_SMALL_NUMBER)
				{
					CmPerPixel = 100.f / PixelsPer100Cm;
				}
			}
		}
	}

	static TMap<TWeakObjectPtr<AActor>, int32> NextSlotByActor;
	if (NextSlotByActor.Num() > 256)
	{
		for (auto It = NextSlotByActor.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
	}
	int32& NextSlot = NextSlotByActor.FindOrAdd(DamagedActor);

	const UBattleDamageWidget* Defaults = GetDefault<UBattleDamageWidget>();
	const TSubclassOf<UBattleDamageWidget> WidgetClass = LoadDefaultDamageWidgetClass();
	if (WidgetClass)
	{
		Defaults = WidgetClass->GetDefaultObject<UBattleDamageWidget>();
	}
	// 짧은 시간 안에 다시 맞았으면 다음 줄로
	struct FRowState { double LastTime = -100.0; int32 Row = 0; };
	static TMap<TWeakObjectPtr<AActor>, FRowState> RowByActor;
	FRowState& RowState = RowByActor.FindOrAdd(DamagedActor);
	RowState.Row = (Now - RowState.LastTime <= Defaults->SplitRowWindow) ? (RowState.Row + 1) % 5 : 0;
	RowState.LastTime = Now;

	const float FontScale = bCritical ? Defaults->CriticalFontScale : 1.f;
	const float Spacing = Defaults->SplitSpacingPixels * FontScale * CmPerPixel;
	const float RowUp = Defaults->SplitRowPixels * FontScale * CmPerPixel * RowState.Row;
	const FVector2D Jitter = Defaults->SplitJitterPixels * CmPerPixel;
	const int32 Count = Parts.Num();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// 홀수 줄은 반 칸 엇갈려 아래 줄 숫자와 세로로 겹치지 않게 한다.
		const float RowShift = (RowState.Row % 2 == 1) ? Spacing * 0.5f : 0.f;
		const float Across = (Index - (Count - 1) * 0.5f) * Spacing + RowShift + Random.FRandRange(-Jitter.X, Jitter.X);
		// 가운데 숫자를 조금 올려 부채꼴로 보이게 하고, 줄마다 위로 쌓는다.
		const float Arc = (Count > 2 && Index == Count / 2) ? Jitter.Y * 2.f : 0.f;
		const float Up = RowUp + Arc + Random.FRandRange(-Jitter.Y, Jitter.Y);
		ShowOneDamageNumber(DamagedActor, NextSlot, Parts[Index], bCritical, Right * Across + ScreenUp * Up);
		NextSlot = (NextSlot + 1) % MaxDamageWidgetsPerActor;
	}
}

UWidgetComponent* UBattleDamageWidget::ShowOneDamageNumber(AActor* DamagedActor, const int32 SlotIndex, const float Value,
	const bool bCritical, const FVector& WorldOffset)
{
	UWidgetComponent* DamageWidgetComponent = FindOrCreateDamageWidgetComponent(DamagedActor, SlotIndex);
	if (!IsValid(DamageWidgetComponent))
	{
		return nullptr;
	}

	DamageWidgetComponent->SetHiddenInGame(false);
	DamageWidgetComponent->SetVisibility(true);

	if (!DamageWidgetComponent->GetUserWidgetObject())
	{
		DamageWidgetComponent->InitWidget();
	}

	if (UBattleDamageWidget* DamageWidget = Cast<UBattleDamageWidget>(DamageWidgetComponent->GetUserWidgetObject()))
	{
		DamageWidget->OwningDamageWidgetComponent = DamageWidgetComponent;
		// 월드 기준 벌림을 부모(루트) 기준으로 바꿔 더한다. 액터가 돌아 있어도 화면에서 가로로 벌어진다.
		FVector LocalOffset = WorldOffset;
		if (const USceneComponent* Parent = DamageWidgetComponent->GetAttachParent())
		{
			LocalOffset = Parent->GetComponentTransform().InverseTransformVectorNoScale(WorldOffset);
		}
		DamageWidgetComponent->SetRelativeLocation(
			GetDamageWidgetRelativeLocation(DamagedActor) +
			FVector(DamageWidget->DamageWidgetXYOffset.X, DamageWidget->DamageWidgetXYOffset.Y, 0.f) +
			LocalOffset
		);
		DamageWidget->UpdateDamageStyled(Value, bCritical);
	}
	return DamageWidgetComponent;
}

FName UBattleDamageWidget::MakeDamageWidgetComponentName(const int32 SlotIndex)
{
	return SlotIndex <= 0 ? DamageWidgetComponentName : FName(*FString::Printf(TEXT("%s_%d"), *DamageWidgetComponentName.ToString(), SlotIndex));
}

UWidgetComponent* UBattleDamageWidget::FindOrCreateDamageWidgetComponent(AActor* DamagedActor, const int32 SlotIndex)
{
	if (!IsValid(DamagedActor))
	{
		return nullptr;
	}

	const FName ComponentName = MakeDamageWidgetComponentName(SlotIndex);

	TArray<UWidgetComponent*> WidgetComponents;
	DamagedActor->GetComponents<UWidgetComponent>(WidgetComponents);

	for (UWidgetComponent* WidgetComponent : WidgetComponents)
	{
		if (!IsValid(WidgetComponent))
		{
			continue;
		}

		const bool bIsNamedDamageComponent = WidgetComponent->GetFName() == ComponentName;
		const TSubclassOf<UUserWidget> WidgetClass = WidgetComponent->GetWidgetClass();
		// 0번 슬롯은 예전처럼 BP에 미리 붙여 둔 데미지 위젯 컴포넌트도 받는다. 나머지 슬롯은 이름으로만 찾는다.
		const bool bUsesDamageWidgetClass = SlotIndex == 0 && WidgetClass && WidgetClass->IsChildOf(StaticClass())
			&& !WidgetComponent->GetFName().ToString().StartsWith(DamageWidgetComponentName.ToString() + TEXT("_"));

		if (bIsNamedDamageComponent || bUsesDamageWidgetClass)
		{
			ConfigureDamageWidgetComponent(WidgetComponent, DamagedActor);
			return WidgetComponent;
		}
	}

	UWidgetComponent* DamageWidgetComponent = NewObject<UWidgetComponent>(DamagedActor, ComponentName);
	if (!IsValid(DamageWidgetComponent))
	{
		return nullptr;
	}

	ConfigureDamageWidgetComponent(DamageWidgetComponent, DamagedActor);
	if (!DamageWidgetComponent->GetWidgetClass())
	{
		return nullptr;
	}

	if (USceneComponent* RootComponent = DamagedActor->GetRootComponent())
	{
		DamageWidgetComponent->SetupAttachment(RootComponent);
	}

	DamagedActor->AddInstanceComponent(DamageWidgetComponent);
	DamageWidgetComponent->RegisterComponent();
	DamageWidgetComponent->InitWidget();

	return DamageWidgetComponent;
}

void UBattleDamageWidget::ConfigureDamageWidgetComponent(UWidgetComponent* DamageWidgetComponent, const AActor* DamagedActor)
{
	if (!IsValid(DamageWidgetComponent))
	{
		return;
	}

	const TSubclassOf<UUserWidget> WidgetClass = DamageWidgetComponent->GetWidgetClass();
	if (!WidgetClass || !WidgetClass->IsChildOf(StaticClass()))
	{
		if (TSubclassOf<UBattleDamageWidget> DamageWidgetClass = LoadDefaultDamageWidgetClass())
		{
			DamageWidgetComponent->SetWidgetClass(DamageWidgetClass);
		}
	}

	DamageWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	DamageWidgetComponent->SetDrawAtDesiredSize(true);
	DamageWidgetComponent->SetDrawSize(FVector2D(80.f, 89.f));
	DamageWidgetComponent->SetPivot(FVector2D(0.5f, 0.5f));
	DamageWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DamageWidgetComponent->SetRelativeLocation(GetDamageWidgetRelativeLocation(DamagedActor));
}

TSubclassOf<UBattleDamageWidget> UBattleDamageWidget::LoadDefaultDamageWidgetClass()
{
	static TWeakObjectPtr<UClass> CachedDamageWidgetClass;
	if (CachedDamageWidgetClass.IsValid())
	{
		return CachedDamageWidgetClass.Get();
	}

	UClass* LoadedDamageWidgetClass = LoadClass<UBattleDamageWidget>(
		nullptr,
		TEXT("/Game/Blueprints/UI/Battle/Damage/WBP_BattleDamageWidget.WBP_BattleDamageWidget_C")
	);

	CachedDamageWidgetClass = LoadedDamageWidgetClass;
	return LoadedDamageWidgetClass;
}

FVector UBattleDamageWidget::GetDamageWidgetRelativeLocation(const AActor* DamagedActor)
{
	if (!IsValid(DamagedActor))
	{
		return FVector(0.f, 0.f, 120.f);
	}

	if (const UCapsuleComponent* CapsuleComponent = DamagedActor->FindComponentByClass<UCapsuleComponent>())
	{
		return FVector(0.f, 0.f, CapsuleComponent->GetScaledCapsuleHalfHeight() + 50.f);
	}

	return FVector(0.f, 0.f, 120.f);
}
