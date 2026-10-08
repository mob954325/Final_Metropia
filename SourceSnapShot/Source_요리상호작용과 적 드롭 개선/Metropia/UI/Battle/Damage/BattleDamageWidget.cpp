#include "BattleDamageWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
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
	SetVisibility(ESlateVisibility::HitTestInvisible);

	if (IsValid(TextBlock_Damage))
	{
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
	if (!IsValid(DamagedActor) || Damage <= 0.f || DamagedActor->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	UWidgetComponent* DamageWidgetComponent = FindOrCreateDamageWidgetComponent(DamagedActor);
	if (!IsValid(DamageWidgetComponent))
	{
		return;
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
		DamageWidgetComponent->SetRelativeLocation(
			GetDamageWidgetRelativeLocation(DamagedActor) +
			FVector(DamageWidget->DamageWidgetXYOffset.X, DamageWidget->DamageWidgetXYOffset.Y, 0.f)
		);
		DamageWidget->UpdateDamage(Damage);
	}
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

		const bool bIsNamedDamageComponent = WidgetComponent->GetFName() == DamageWidgetComponentName;
		const TSubclassOf<UUserWidget> WidgetClass = WidgetComponent->GetWidgetClass();
		const bool bUsesDamageWidgetClass = WidgetClass && WidgetClass->IsChildOf(StaticClass());

		if (bIsNamedDamageComponent || bUsesDamageWidgetClass)
		{
			ConfigureDamageWidgetComponent(WidgetComponent, DamagedActor);
			return WidgetComponent;
		}
	}

	UWidgetComponent* DamageWidgetComponent = NewObject<UWidgetComponent>(DamagedActor, DamageWidgetComponentName);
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
