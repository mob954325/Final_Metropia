/*
* [261104] DT 원본을 유지하며 호출기별 화면 오프셋을 복사한 효과에 합산
* @date 2026-11-04
*/
/*
* [261104] 화면 고정 알림은 그라데이션 안내 박스에 DT 문구와 효과를 함께 전달
* @date 2026-11-04
*/
/*
* [261104] 호출 경고 위젯에 화면 고정 표시 옵션 적용
* @date 2026-11-04
*/
/*
* [261006] 공용 DT 프리셋 조회 및 로컬 플레이어별 알림 생성 구현
* [261006] 문구 DT를 서브시스템에서 조회하는 정적 함수 구현
* @date 2026-10-06
*/
#include "MetropiaInteractionNoticeFunctionLibrary.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/GameInstance/SubSystem/MetropiaInteractionNoticeSubsystem.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionNoticeSettings.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionNoticeWidget.h"
#include "Metropia/UI/Battle/Escape/MetropiaEscapeTimerWidget.h"

FText UMetropiaInteractionNoticeFunctionLibrary::GetInteractionNoticeText(
	const UObject* WorldContextObject, FName TextRowName)
{
	const UWorld* World = IsValid(WorldContextObject) ? WorldContextObject->GetWorld() : nullptr;
	UGameInstance* GameInstance = IsValid(World) ? World->GetGameInstance() : nullptr;
	const UMetropiaInteractionNoticeSubsystem* Subsystem = IsValid(GameInstance)
		? GameInstance->GetSubsystem<UMetropiaInteractionNoticeSubsystem>() : nullptr;

	FText Text;
	if (IsValid(Subsystem))
	{
		Subsystem->FindNoticeText(TextRowName, Text);
	}
	return Text;
}

bool UMetropiaInteractionNoticeFunctionLibrary::ShowInteractionNotice(
	AActor* TargetActor, const FText& Text, FName EffectRowName, bool bFixedToScreen,
	FVector2D AdditionalScreenOffset)
{
	if (!IsValid(TargetActor) || Text.IsEmpty() || EffectRowName.IsNone() || AdditionalScreenOffset.ContainsNaN())
	{
		return false;
	}
	UWorld* World = TargetActor->GetWorld();
	if (!IsValid(World) || !World->IsGameWorld() || World->IsNetMode(NM_DedicatedServer))
	{
		return false;
	}
	UDataTable* Table = GetDefault<UMetropiaInteractionNoticeSettings>()->EffectTable.LoadSynchronous();
	if (!IsValid(Table) || Table->GetRowStruct() != FMetropiaInteractionNoticeEffectRow::StaticStruct())
	{
		UE_LOG(LogTemp, Warning, TEXT("상호작용 알림 효과 DT가 없거나 행 구조체가 다릅니다."));
		return false;
	}
	const FMetropiaInteractionNoticeEffectRow* Effect = Table->FindRow<FMetropiaInteractionNoticeEffectRow>(
		EffectRowName, TEXT("ShowInteractionNotice"));
	if (!Effect || !FMath::IsFinite(Effect->Duration) || Effect->Duration <= 0.f ||
		!FMath::IsFinite(Effect->FadeInTime) || Effect->FadeInTime < 0.f ||
		!FMath::IsFinite(Effect->FadeOutTime) || Effect->FadeOutTime < 0.f ||
		!FMath::IsFinite(Effect->BlinkInterval) || Effect->BlinkInterval < 0.f || Effect->FontSize < 1 ||
		Effect->LocalWorldOffset.ContainsNaN() || Effect->ScreenOffset.ContainsNaN())
	{
		UE_LOG(LogTemp, Warning, TEXT("상호작용 알림 효과 값이 올바르지 않습니다: %s"), *EffectRowName.ToString());
		return false;
	}
	FMetropiaInteractionNoticeEffectRow AppliedEffect = *Effect;
	AppliedEffect.ScreenOffset += AdditionalScreenOffset;
	if (bFixedToScreen)
	{
		UClass* WidgetClass = GetDefault<UMetropiaInteractionNoticeSettings>()->ScreenNoticeWidgetClass.LoadSynchronous();
		if (!IsValid(WidgetClass) || WidgetClass->HasAnyClassFlags(CLASS_Abstract))
		{
			return false;
		}
		TArray<UUserWidget*> ExistingBanners;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, ExistingBanners,
			UMetropiaEscapeTimerWidget::StaticClass(), false);
		bool bBannerShown = false;
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PlayerController = It->Get();
			if (!IsValid(PlayerController) || !PlayerController->IsLocalController() || !PlayerController->GetLocalPlayer())
			{
				continue;
			}
			UMetropiaEscapeTimerWidget* Banner = CreateWidget<UMetropiaEscapeTimerWidget>(PlayerController, WidgetClass);
			if (!Banner || !Banner->AddToPlayerScreen(10))
			{
				continue;
			}
			// 위치와 배경은 기존 WBP 배치를 유지하고 문구 연출은 DT에서 적용한다.
			Banner->StartNotice(TargetActor, Text, AppliedEffect);
			for (UUserWidget* Existing : ExistingBanners)
			{
				UMetropiaEscapeTimerWidget* Previous = Cast<UMetropiaEscapeTimerWidget>(Existing);
				if (Previous && Previous->GetOwningPlayer() == PlayerController && Previous->GetNoticeTarget() == TargetActor)
				{
					Previous->CancelCountdown();
				}
			}
			bBannerShown = true;
		}
		return bBannerShown;
	}
	TArray<UUserWidget*> ExistingWidgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, ExistingWidgets,
		UMetropiaInteractionNoticeWidget::StaticClass(), false);
	bool bShown = false;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PlayerController = It->Get();
		if (!IsValid(PlayerController) || !PlayerController->IsLocalController() || !PlayerController->GetLocalPlayer())
		{
			continue;
		}
		UMetropiaInteractionNoticeWidget* Widget = CreateWidget<UMetropiaInteractionNoticeWidget>(
			PlayerController, UMetropiaInteractionNoticeWidget::StaticClass());
		if (!Widget)
		{
			continue;
		}
		Widget->InitializeNotice(TargetActor, Text, AppliedEffect, bFixedToScreen);
		if (Widget->AddToPlayerScreen(10))
		{
			for (UUserWidget* Existing : ExistingWidgets)
			{
				UMetropiaInteractionNoticeWidget* Notice = Cast<UMetropiaInteractionNoticeWidget>(Existing);
				if (Notice && Notice->GetOwningPlayer() == PlayerController && Notice->GetNoticeTarget() == TargetActor)
				{
					Notice->RemoveFromParent();
				}
			}
			bShown = true;
		}
	}
	return bShown;
}
