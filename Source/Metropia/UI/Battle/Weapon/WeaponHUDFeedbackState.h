#pragma once
#include <algorithm>
#include <cmath>

struct FWeaponHUDFeedbackConfig
{
    float EquipDuration = 0.45f;
    int EquipFlashCount = 2;
    float RecoilDistance = 4.f;
    float RecoilDuration = 0.12f;
    float RecoilPeakFraction = 1.f / 6.f;
    float AmmoScale = 1.15f;
    float AmmoDuration = 0.15f;
    float AmmoPeakFraction = 7.f / 30.f;
    int LowAmmoThreshold = 3;
    float LowAmmoPeriod = 0.6f;
    float LowAmmoMinOpacity = 0.3f;
    float LowAmmoMaxOpacity = 0.7f;
    float SpentDuration = 0.1f;
    float ReturnDuration = 0.2f;
    int ReturnFlashCount = 1;
};

// Presentation state only: never equips weapons or changes ammunition.
struct FWeaponHUDFeedbackState
{
    enum class EAccent { None, Green, Red };
    enum class EEffect { None, Equip, LowAmmo, Spent, Return };
    struct FFrame
    {
        EAccent Accent = EAccent::None;
        EEffect Effect = EEffect::None;
        float Outline = 0.f;
        float Recoil = 0.f;
        float AmmoScale = 1.f;
        bool LowAmmo = false;
    };

    void Configure(const FWeaponHUDFeedbackConfig& InConfig)
    {
        Config = InConfig;
        Config.EquipDuration = NonNegative(Config.EquipDuration);
        Config.EquipFlashCount = std::max(0, Config.EquipFlashCount);
        Config.RecoilDistance = NonNegative(Config.RecoilDistance);
        Config.RecoilDuration = NonNegative(Config.RecoilDuration);
        Config.RecoilPeakFraction = Fraction(Config.RecoilPeakFraction);
        Config.AmmoScale = std::max(0.01f, Finite(Config.AmmoScale, 1.f));
        Config.AmmoDuration = NonNegative(Config.AmmoDuration);
        Config.AmmoPeakFraction = Fraction(Config.AmmoPeakFraction);
        Config.LowAmmoThreshold = std::max(0, Config.LowAmmoThreshold);
        Config.LowAmmoPeriod = std::max(0.01f, NonNegative(Config.LowAmmoPeriod));
        Config.LowAmmoMinOpacity = std::clamp(Finite(Config.LowAmmoMinOpacity, 0.f), 0.f, 1.f);
        Config.LowAmmoMaxOpacity = std::clamp(Finite(Config.LowAmmoMaxOpacity, 1.f), Config.LowAmmoMinOpacity, 1.f);
        Config.SpentDuration = NonNegative(Config.SpentDuration);
        Config.ReturnDuration = NonNegative(Config.ReturnDuration);
        Config.ReturnFlashCount = std::max(0, Config.ReturnFlashCount);
    }

    void Observe(const void* Weapon, bool BaseWeapon, int TotalAmmo, bool InfiniteReserve)
    {
        if (Weapon != CurrentWeapon)
        {
            const bool Returning = Spent && BaseWeapon && Weapon;
            Pulse = Initialized && Weapon ? (Returning ? EPulse::Return : EPulse::Equip) : EPulse::None;
            PulseTime = 0.f;
            ShotActive = false;
            WarningTime = 0.f;
            CurrentWeapon = Weapon;
        }
        Initialized = true;
        LowAmmo = Weapon && !BaseWeapon && !InfiniteReserve && TotalAmmo <= Config.LowAmmoThreshold;
        Spent = Weapon && !BaseWeapon && !InfiniteReserve && TotalAmmo <= 0;
    }
    void Shot(const void* Weapon)
    {
        if (Weapon && Weapon == CurrentWeapon) { ShotTime = 0.f; ShotActive = true; }
    }
    void Tick(float Seconds)
    {
        Seconds = NonNegative(Seconds);
        PulseTime += Seconds;
        if (ShotActive)
        {
            ShotTime += Seconds;
            if (ShotTime >= std::max(Config.RecoilDuration, Config.AmmoDuration)) ShotActive = false;
        }
        WarningTime = std::fmod(WarningTime + Seconds, Config.LowAmmoPeriod);
        if (PulseTime >= (Pulse == EPulse::Return ? Config.SpentDuration + Config.ReturnDuration : Config.EquipDuration)) Pulse = EPulse::None;
    }
    void Reset()
    {
        const auto SavedConfig = Config;
        *this = FWeaponHUDFeedbackState{};
        Config = SavedConfig;
    }
    FFrame Frame() const
    {
        FFrame Result;
        Result.LowAmmo = LowAmmo;
        if (ShotActive)
        {
            Result.Recoil = Config.RecoilDistance * Kick(ShotTime, Config.RecoilDuration * Config.RecoilPeakFraction, Config.RecoilDuration);
            Result.AmmoScale = 1.f + (Config.AmmoScale - 1.f) * Kick(ShotTime, Config.AmmoDuration * Config.AmmoPeakFraction, Config.AmmoDuration);
        }
        if (Pulse == EPulse::Return && PulseTime < Config.SpentDuration + Config.ReturnDuration)
        {
            Result.Accent = PulseTime < Config.SpentDuration ? EAccent::Red : EAccent::Green;
            Result.Effect = PulseTime < Config.SpentDuration ? EEffect::Spent : EEffect::Return;
            Result.Outline = PulseTime < Config.SpentDuration
                ? Wave(PulseTime, Config.SpentDuration)
                : Wave(PulseTime - Config.SpentDuration, Config.ReturnDuration, Config.ReturnFlashCount);
        }
        else if (Pulse == EPulse::Equip && Config.EquipFlashCount > 0 && PulseTime < Config.EquipDuration)
        {
            Result.Accent = EAccent::Green;
            Result.Effect = EEffect::Equip;
            Result.Outline = Wave(PulseTime, Config.EquipDuration, Config.EquipFlashCount);
        }
        else if (LowAmmo)
        {
            Result.Accent = EAccent::Red;
            Result.Effect = EEffect::LowAmmo;
            Result.Outline = Config.LowAmmoMinOpacity + (Config.LowAmmoMaxOpacity - Config.LowAmmoMinOpacity) * Wave(WarningTime, Config.LowAmmoPeriod);
        }
        return Result;
    }

private:
    enum class EPulse { None, Equip, Return };
    static float Finite(float Value, float Fallback) { return std::isfinite(Value) ? Value : Fallback; }
    static float NonNegative(float Value) { return std::max(0.f, Finite(Value, 0.f)); }
    static float Fraction(float Value) { return std::clamp(Finite(Value, 0.5f), 0.001f, 0.999f); }
    static float Kick(float Time, float Peak, float Duration)
    {
        if (Duration <= 0.f || Time >= Duration) return 0.f;
        return Time < Peak ? Time / Peak : (Duration - Time) / (Duration - Peak);
    }
    static float Wave(float Time, float Duration, int Count = 1)
    {
        if (Duration <= 0.f || Count <= 0) return 0.f;
        return 0.5f - 0.5f * std::cos(6.28318530718f * Time * Count / Duration);
    }
    const void* CurrentWeapon = nullptr;
    EPulse Pulse = EPulse::None;
    float PulseTime = 0.f;
    float ShotTime = 0.f;
    float WarningTime = 0.f;
    bool Initialized = false;
    bool Spent = false;
    bool LowAmmo = false;
    bool ShotActive = false;
    FWeaponHUDFeedbackConfig Config;
};
