#include "MetropiaPlayerSlowCueNotify.h"



#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"

AMetropiaPlayerSlowCueNotify::AMetropiaPlayerSlowCueNotify()
{
	bUniqueInstancePerInstigator = false;
	bUniqueInstancePerSourceObject = false;
	bAllowMultipleOnActiveEvents = false;
	bAllowMultipleWhileActiveEvents = false;
	DefaultPlacementInfo.AttachPolicy = EGameplayCueNotify_AttachPolicy::AttachToTarget;
	DefaultPlacementInfo.AttachmentRule = EAttachmentRule::KeepWorld;
	DefaultPlacementInfo.bOverrideRotation = true;
	DefaultPlacementInfo.RotationOverride = FRotator::ZeroRotator;
}

bool AMetropiaPlayerSlowCueNotify::WhileActive_Implementation(AActor* Target,
	const FGameplayCueParameters& Parameters)
{
	if (!IsValid(Target))
	{
		return false;
	}
	FGameplayCueParameters FeetParameters = Parameters;
	if (const ACharacter* Character = Cast<ACharacter>(Target))
	{
		UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
		FeetParameters.TargetAttachComponent = Capsule;
		FeetParameters.Location = Capsule->GetComponentLocation()
			- FVector::UpVector * (Capsule->GetScaledCapsuleHalfHeight() - FootHeightOffset);
		// Placement must come from the target's feet, never an attack hit result.
		FeetParameters.EffectContext = FGameplayEffectContextHandle();
	}
	return Super::WhileActive_Implementation(Target, FeetParameters);
}

