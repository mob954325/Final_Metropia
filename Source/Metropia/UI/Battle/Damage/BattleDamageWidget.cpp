#include "BattleDamageWidget.h"
#include "MetropiaDamagePresentation.h"
#include "MetropiaDamageWidgetComponent.h"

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

void UBattleDamageWidget::UpdateDamage(const float Damage)
{
	UpdateDamageStyled(Damage, false);
}

void UBattleDamageWidget::UpdateDamageStyled(const float Damage, const bool bCritical)
{
	// The authored animation remains in the BP for compatibility, but must not
	// compete with the pop/settle/rise presentation on reused widgets.
	StopAllAnimations();
	if (!bPresentationDefaultsCached)
	{
		DefaultRenderTransform = GetRenderTransform();
		DefaultRenderOpacity = GetRenderOpacity();
		bPresentationDefaultsCached = true;
	}
	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	SetVisibility(ESlateVisibility::HitTestInvisible);
	ActiveShotPresentationId.Invalidate();
	UpdateDamageTextAndStyle(Damage, bCritical);

	bDamageAnimationActive = true;
	ApplyDamageAnimation(0.0);
	if (UWorld* World = GetWorld())
	{
		DamageAnimationStartTime = World->GetTimeSeconds();
		FTimerManagerTimerParameters TimerParameters;
		TimerParameters.bLoop = true;
		TimerParameters.bMaxOncePerFrame = true;
		World->GetTimerManager().SetTimer(DamageAnimationTimerHandle, this,
			&UBattleDamageWidget::UpdateDamageAnimation, 1.f / 60.f, TimerParameters);
	}
}

void UBattleDamageWidget::UpdateDamageTextAndStyle(const float Damage, const bool bCritical)
{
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
}

void UBattleDamageWidget::UpdateDamageAnimation()
{
	if (const UWorld* World = GetWorld())
	{
		ApplyDamageAnimation(World->GetTimeSeconds() - DamageAnimationStartTime);
	}
}

void UBattleDamageWidget::ApplyDamageAnimation(const double ElapsedSeconds)
{
	const MetropiaDamagePresentation::FFrame Frame = MetropiaDamagePresentation::Sample(ElapsedSeconds);
	FWidgetTransform Transform = DefaultRenderTransform;
	Transform.Scale *= Frame.Scale;
	Transform.Translation.Y -= Frame.Rise;
	SetRenderTransform(Transform);
	SetRenderOpacity(DefaultRenderOpacity * Frame.Opacity);
	if (Frame.bFinished)
	{
		HideDamageWidget();
	}
}

FBox2D UBattleDamageWidget::GetDamageAnimationBounds(const FVector2D& LayoutSize, const FVector2D& ComponentPivot) const
{
	const FVector2D RenderPivot = LayoutSize * FVector2D(0.5, 0.5);
	const FVector2D LayoutOrigin = -LayoutSize * ComponentPivot;
	const FVector2D Corners[] = { FVector2D::ZeroVector, FVector2D(LayoutSize.X, 0.), LayoutSize, FVector2D(0., LayoutSize.Y) };
	FBox2D Bounds(ForceInit);
	// Scale and translation are linear between these extrema; their transformed
	// corners bound the entire animation, including authored rotation/shear.
	for (const double Time : {0.0, 0.1, 0.18, 0.55})
	{
		const MetropiaDamagePresentation::FFrame Frame = MetropiaDamagePresentation::Sample(Time);
		FWidgetTransform Transform = DefaultRenderTransform;
		Transform.Scale *= Frame.Scale;
		Transform.Translation.Y -= Frame.Rise;
		for (const FVector2D& Corner : Corners)
		{
			Bounds += FVector2D(TransformPoint(Transform.ToSlateRenderTransform(), Corner - RenderPivot)) + RenderPivot + LayoutOrigin;
		}
	}
	return Bounds;
}

void UBattleDamageWidget::NativeDestruct()
{
	HideDamageWidget();
	Super::NativeDestruct();
}

void UBattleDamageWidget::HideDamageWidget()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DamageAnimationTimerHandle);
	}

	bDamageAnimationActive = false;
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
	if (!IsValid(DamagedActor) || Damage <= 0.f || DamagedActor->GetNetMode() == NM_DedicatedServer
		|| !DamagedActor->GetWorld() || DamagedActor->GetWorld()->bIsTearingDown)
	{
		return;
	}

	// 숫자는 매 타격 무작위로 나눈다. 합은 표시 데미지(반올림)와 같다.
	static FRandomStream Random(FPlatformTime::Cycles());
	struct FShotPresentation
	{
		float TotalDamage = 0.f;
		bool bAnyCritical = false;
		double LastHitTime = 0.0;
		FGuid Id;
		TArray<float> Parts;
		TArray<TWeakObjectPtr<UBattleDamageWidget>> Widgets;
	};
	TSharedPtr<FShotPresentation> ShotSequence;
	if (Split.ShotPresentationId.IsValid())
	{
		using FShotMap = TMap<FGuid, TSharedPtr<FShotPresentation>>;
		static TMap<TWeakObjectPtr<AActor>, FShotMap> ShotsByTarget;
		for (auto It = ShotsByTarget.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid()) { It.RemoveCurrent(); }
		}
		FShotMap& Shots = ShotsByTarget.FindOrAdd(DamagedActor);
		const double HitTime = DamagedActor->GetWorld()->GetTimeSeconds();
		for (auto It = Shots.CreateIterator(); It; ++It)
		{
			// Retain completed IDs beyond the default five-second projectile life
			// so a late pellet cannot replay an expired sequence.
			if (HitTime - It.Value()->LastHitTime > 30.0) { It.RemoveCurrent(); }
		}
		if (const TSharedPtr<FShotPresentation>* Existing = Shots.Find(Split.ShotPresentationId))
		{
			FShotPresentation& Shot = **Existing;
			Shot.TotalDamage += Damage;
			Shot.bAnyCritical |= bCritical;
			Shot.LastHitTime = HitTime;
			const int32 Total = FMath::RoundToInt(Shot.TotalDamage);
			const TArray<int32> Updated = Split.Split(Total, Random);
			if (!Split.IsSplit())
			{
				Shot.Parts[0] = Shot.TotalDamage;
			}
			else if (Updated.Num() == Shot.Parts.Num())
			{
				for (int32 Index = 0; Index < Updated.Num(); ++Index) { Shot.Parts[Index] = Updated[Index]; }
			}
			else
			{
				// Keep the originally scheduled number count even when integer ratio
				// limits would now choose another count. Preserve the displayed sum.
				float PreviousTotal = 0.f;
				for (const float Part : Shot.Parts) { PreviousTotal += Part; }
				int32 Remaining = Total;
				for (float& Part : Shot.Parts)
				{
					Part = FMath::FloorToInt(Total * (PreviousTotal > 0.f ? Part / PreviousTotal : 1.f / Shot.Parts.Num()));
					Remaining -= static_cast<int32>(Part);
				}
				for (int32 Index = 0; Remaining > 0; ++Index, --Remaining) { Shot.Parts[Index % Shot.Parts.Num()] += 1.f; }
			}
			for (int32 Index = 0; Index < Shot.Widgets.Num(); ++Index)
			{
				UBattleDamageWidget* Number = Shot.Widgets[Index].Get();
				if (IsValid(Number) && Number->bDamageAnimationActive && Number->ActiveShotPresentationId == Shot.Id)
				{
					Number->UpdateDamageTextAndStyle(Shot.Parts[Index], Shot.bAnyCritical);
				}
			}
			// Values may change, but a shot never schedules a second animation.
			return;
		}
		ShotSequence = MakeShared<FShotPresentation>();
		ShotSequence->TotalDamage = Damage;
		ShotSequence->bAnyCritical = bCritical;
		ShotSequence->LastHitTime = HitTime;
		ShotSequence->Id = Split.ShotPresentationId;
		Shots.Add(Split.ShotPresentationId, ShotSequence);
	}
	TArray<float> Parts;
	if (Split.IsSplit())
	{
		for (const int32 Part : Split.Split(FMath::RoundToInt(Damage), Random))
		{
			Parts.Add(Part);
		}
	}
	else
	{
		Parts.Add(Damage);
	}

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

	const UBattleDamageWidget* Defaults = GetDefault<UBattleDamageWidget>();
	const TSubclassOf<UBattleDamageWidget> WidgetClass = LoadDefaultDamageWidgetClass();
	if (WidgetClass)
	{
		Defaults = WidgetClass->GetDefaultObject<UBattleDamageWidget>();
	}
	// 짧은 시간 안에 다시 맞았으면 다음 줄로
	struct FRowState { double LastTime = -100.0; int32 Row = 0; };
	static TMap<TWeakObjectPtr<AActor>, FRowState> RowByActor;
	if (RowByActor.Num() > 256)
	{
		for (auto It = RowByActor.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid()) { It.RemoveCurrent(); }
		}
	}
	FRowState& RowState = RowByActor.FindOrAdd(DamagedActor);
	RowState.Row = (Now - RowState.LastTime <= Defaults->SplitRowWindow) ? (RowState.Row + 1) % 5 : 0;
	RowState.LastTime = Now;

	const float FontScale = bCritical ? Defaults->CriticalFontScale : 1.f;
	const float Spacing = Defaults->SplitSpacingPixels * FontScale * CmPerPixel;
	const float RowUp = Defaults->SplitRowPixels * FontScale * CmPerPixel * RowState.Row;
	const FVector2D Jitter = Defaults->SplitJitterPixels * CmPerPixel;
	const int32 Count = Parts.Num();
	if (ShotSequence)
	{
		ShotSequence->Parts = Parts;
		ShotSequence->Widgets.SetNum(Count);
	}
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// 홀수 줄은 반 칸 엇갈려 아래 줄 숫자와 세로로 겹치지 않게 한다.
		const float RowShift = (RowState.Row % 2 == 1) ? Spacing * 0.5f : 0.f;
		const float Across = (Index - (Count - 1) * 0.5f) * Spacing + RowShift + Random.FRandRange(-Jitter.X, Jitter.X);
		// 가운데 숫자를 조금 올려 부채꼴로 보이게 하고, 줄마다 위로 쌓는다.
		const float Arc = (Count > 2 && Index == Count / 2) ? Jitter.Y * 2.f : 0.f;
		const float Up = RowUp + Arc + Random.FRandRange(-Jitter.Y, Jitter.Y);
		const FVector Offset = Right * Across + ScreenUp * Up;
		const float Value = Parts[Index];
		const TWeakObjectPtr<AActor> WeakActor(DamagedActor);
		const auto DisplayNumber = [WeakActor, Value, bCritical, Offset, ShotSequence, Index]()
		{
			AActor* Actor = WeakActor.Get();
			if (!IsValid(Actor) || !Actor->GetWorld() || Actor->GetWorld()->bIsTearingDown) { return; }
			const float LatestValue = ShotSequence ? ShotSequence->Parts[Index] : Value;
			const bool bLatestCritical = ShotSequence ? ShotSequence->bAnyCritical : bCritical;
			UWidgetComponent* Component = ShowOneDamageNumber(Actor, LatestValue, bLatestCritical, Offset);
			if (ShotSequence && IsValid(Component))
			{
				if (UBattleDamageWidget* Number = Cast<UBattleDamageWidget>(Component->GetUserWidgetObject()))
				{
					Number->ActiveShotPresentationId = ShotSequence->Id;
					ShotSequence->Widgets[Index] = Number;
				}
			}
		};
		if (Index == 0)
		{
			DisplayNumber();
		}
		else
		{
			// Each hit owns its delays. Later attacks never wait behind this group.
			FTimerDelegate DisplayNumberDelegate = FTimerDelegate::CreateWeakLambda(DamagedActor, DisplayNumber);
			FTimerHandle DisplayHandle;
			DamagedActor->GetWorld()->GetTimerManager().SetTimer(DisplayHandle, DisplayNumberDelegate,
				static_cast<float>(MetropiaDamagePresentation::DelayForNumber(Index)), false);
		}
	}
}

UWidgetComponent* UBattleDamageWidget::ShowOneDamageNumber(AActor* DamagedActor, const float Value,
	const bool bCritical, const FVector& WorldOffset)
{
	UWidgetComponent* DamageWidgetComponent = FindOrCreateDamageWidgetComponent(DamagedActor);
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

UWidgetComponent* UBattleDamageWidget::FindOrCreateDamageWidgetComponent(AActor* DamagedActor)
{
	if (!IsValid(DamagedActor))
	{
		return nullptr;
	}

	TArray<UWidgetComponent*> WidgetComponents;
	DamagedActor->GetComponents<UWidgetComponent>(WidgetComponents);

	for (UWidgetComponent* WidgetComponent : WidgetComponents)
	{
		if (!IsValid(WidgetComponent))
		{
			continue;
		}

		const TSubclassOf<UUserWidget> WidgetClass = WidgetComponent->GetWidgetClass();
		if (WidgetClass && WidgetClass->IsChildOf(StaticClass()))
		{
			if (!WidgetComponent->IsA<UMetropiaDamageWidgetComponent>())
			{
				// Legacy BP components have no screen-placement hook. Keep the
				// authored component intact, but display through the bounded pool.
				WidgetComponent->SetVisibility(false);
				WidgetComponent->SetHiddenInGame(true);
				continue;
			}
			const UBattleDamageWidget* Widget = Cast<UBattleDamageWidget>(WidgetComponent->GetUserWidgetObject());
			if (Widget && Widget->bDamageAnimationActive) { continue; }
			ConfigureDamageWidgetComponent(WidgetComponent, DamagedActor);
			return WidgetComponent;
		}
	}

	const FName ComponentName = MakeUniqueObjectName(DamagedActor, UMetropiaDamageWidgetComponent::StaticClass(), DamageWidgetComponentName);
	UWidgetComponent* DamageWidgetComponent = NewObject<UMetropiaDamageWidgetComponent>(DamagedActor, ComponentName);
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
