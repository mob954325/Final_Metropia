#pragma once

#include "CoreMinimal.h"
#include "WeaponHUDFeedbackState.h"
#include "MetropiaWeaponHUDFeedbackSettings.generated.h"

// Designer settings on WBP_BattleMainWidget -> Class Defaults -> Weapon HUD Feedback.
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaWeaponHUDFeedbackSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Equip")
    FLinearColor EquipColor = FLinearColor(FColor::FromHex(TEXT("59E66B")));
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Equip", meta=(ClampMin="0", Units="s", ToolTip="장착 점멸 전체 시간. 0이면 장착 점멸을 끕니다."))
    float EquipDuration = 0.45f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Equip", meta=(ClampMin="0", ToolTip="전체 장착 연출 동안 점멸 횟수. 0이면 끕니다."))
    int32 EquipFlashCount = 2;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot", meta=(ClampMin="0", ToolTip="아이콘의 최대 이동 거리. DPI 적용 전 HUD 단위입니다."))
    float RecoilDistance = 4.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot", meta=(ToolTip="반동 방향. (-1,0)은 왼쪽, (0,-1)은 위쪽. 길이는 정규화합니다."))
    FVector2D RecoilDirection = FVector2D(-1.f, 0.f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot", meta=(ClampMin="0", Units="s", ToolTip="아이콘 반동 전체 시간. 0이면 반동을 끕니다."))
    float RecoilDuration = 0.12f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot", meta=(ClampMin="0.001", ClampMax="0.999", ToolTip="전체 반동 시간 중 최대 이동에 도달하는 시점의 비율."))
    float RecoilPeakFraction = 1.f / 6.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot", meta=(ClampMin="0.01", ToolTip="탄약 숫자의 최대/최소 배율. 1.15는 115% 확대, 0.8은 80% 축소, 1은 크기 변화 없음."))
    float AmmoScale = 1.15f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot", meta=(ClampMin="0", Units="s", ToolTip="탄약 숫자 크기 변화 전체 시간. 0이면 끕니다."))
    float AmmoDuration = 0.15f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shot", meta=(ClampMin="0.001", ClampMax="0.999", ToolTip="숫자 크기 변화 시간 중 지정 배율에 도달하는 시점의 비율."))
    float AmmoPeakFraction = 7.f / 30.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Low Ammo")
    FLinearColor LowAmmoOutlineColor = FLinearColor(FColor::FromHex(TEXT("FF4D57")));
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Low Ammo")
    FLinearColor LowAmmoTextColor = FLinearColor(FColor::FromHex(TEXT("FF4D57")));
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Low Ammo", meta=(ClampMin="0", ToolTip="임시 무기의 장탄 + 유한 예비 탄약 합계가 이 값 이하면 경고. 기본 권총은 제외합니다."))
    int32 LowAmmoThreshold = 3;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Low Ammo", meta=(ClampMin="0.01", Units="s"))
    float LowAmmoPeriod = 0.6f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Low Ammo", meta=(ClampMin="0", ClampMax="1"))
    float LowAmmoMinOpacity = 0.3f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Low Ammo", meta=(ClampMin="0", ClampMax="1", ToolTip="최솟값 이상으로 설정합니다. 두 값이 같으면 점멸 없이 일정 밝기로 유지합니다."))
    float LowAmmoMaxOpacity = 0.7f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base Weapon Return")
    FLinearColor SpentColor = FLinearColor(FColor::FromHex(TEXT("FF4D57")));
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base Weapon Return", meta=(ClampMin="0", Units="s", ToolTip="소진 테두리 점멸 시간. 실제 권총 전환을 지연시키지 않습니다. 0이면 생략합니다."))
    float SpentDuration = 0.1f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base Weapon Return")
    FLinearColor ReturnColor = FLinearColor(FColor::FromHex(TEXT("59E66B")));
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base Weapon Return", meta=(ClampMin="0", Units="s"))
    float ReturnDuration = 0.2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Base Weapon Return", meta=(ClampMin="0"))
    int32 ReturnFlashCount = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Outline and Glow", meta=(ClampMin="0", ClampMax="1", ToolTip="테두리 전체 불투명도 배율. 0이면 외곽선과 글로우를 모두 숨깁니다."))
    float OutlineOpacity = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Outline and Glow", meta=(ClampMin="0", ClampMax="1", ToolTip="테두리 대비 글로우 불투명도 배율. 0이면 글로우만 끕니다."))
    float GlowOpacity = 0.38f;

    FWeaponHUDFeedbackConfig MakeTimingConfig() const
    {
        FWeaponHUDFeedbackConfig Result;
        Result.EquipDuration = EquipDuration;
        Result.EquipFlashCount = EquipFlashCount;
        Result.RecoilDistance = RecoilDistance;
        Result.RecoilDuration = RecoilDuration;
        Result.RecoilPeakFraction = RecoilPeakFraction;
        Result.AmmoScale = AmmoScale;
        Result.AmmoDuration = AmmoDuration;
        Result.AmmoPeakFraction = AmmoPeakFraction;
        Result.LowAmmoThreshold = LowAmmoThreshold;
        Result.LowAmmoPeriod = LowAmmoPeriod;
        Result.LowAmmoMinOpacity = LowAmmoMinOpacity;
        Result.LowAmmoMaxOpacity = LowAmmoMaxOpacity;
        Result.SpentDuration = SpentDuration;
        Result.ReturnDuration = ReturnDuration;
        Result.ReturnFlashCount = ReturnFlashCount;
        return Result;
    }
};
