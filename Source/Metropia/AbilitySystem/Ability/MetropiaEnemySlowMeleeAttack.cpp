#include "MetropiaEnemySlowMeleeAttack.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"

void UMetropiaEnemySlowMeleeAttack::OnAttackToActor(AActor* TargetActor)
{
    Super::OnAttackToActor(TargetActor);

    if (!TargetActor)
    {
        return;
    }

    if (!SlowGameplayEffectClass)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[SlowAttack] SlowGameplayEffectClass is null"));

        return;
    }

    // CallDamage() 이후 죽었다면 Slow는 적용하지 않는다.
    if (TargetActor->Implements<UMetropiaCombatInterface>())
    {
        if (IMetropiaCombatInterface::Execute_IsDead(TargetActor))
        {
            return;
        }
    }

    UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
    UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);

    if (!SourceASC || !TargetASC)
    {
        return;
    }

    /*
     * 30% 감소라면:
     *
     * SlowPercent     = 30
     * SpeedMultiplier = 0.7
     */
    const float SpeedMultiplier =
        FMath::Clamp(
            1.0f - (SlowPercent / 100.0f),
            0.0f,
            1.0f);

    FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();

    EffectContext.AddSourceObject(this);

    FGameplayEffectSpecHandle SpecHandle =
        SourceASC->MakeOutgoingSpec(
            SlowGameplayEffectClass,
            GetAbilityLevel(),
            EffectContext);

    if (!SpecHandle.IsValid() ||
        !SpecHandle.Data.IsValid())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[SlowAttack] Failed to create GameplayEffectSpec"));
        return;
    }

    /*
     * GE_Debuff_Slow의
     * Duration Policy = Has Duration 이어야 한다.
     */
    SpecHandle.Data->SetDuration(
        SlowDuration,
        true);

    /*
     * GE_Debuff_Slow
     *
     * Modifier:
     *
     * MoveSpeed
     * Multiply
     * SetByCaller
     *
     * Debuff.Slow.Multiplier
     */
    const FGameplayTag SlowMultiplierTag = FGameplayTag::RequestGameplayTag(FName(TEXT("Debuff.Slow.Multiplier")));

    SpecHandle.Data->SetSetByCallerMagnitude(
        SlowMultiplierTag,
        SpeedMultiplier);

    const FActiveGameplayEffectHandle ActiveEffectHandle =
        SourceASC->ApplyGameplayEffectSpecToTarget(
            *SpecHandle.Data.Get(),
            TargetASC);

    if (ActiveEffectHandle.IsValid())
    {
        UE_LOG(
            LogTemp,
            Display,
            TEXT(
                "[SlowAttack] Target=%s Slow=%.1f%% Multiplier=%.2f Duration=%.2f"),
            *TargetActor->GetName(),
            SlowPercent,
            SpeedMultiplier,
            SlowDuration);
    }
}
