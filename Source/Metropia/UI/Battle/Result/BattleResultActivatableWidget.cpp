/*
* [261030] 전리품 그리드에 Details의 아이템 태그 필터 적용
* @date 2026-10-30
* [260930] 계속하기 버튼 클릭 시 ContinueLevel로 이동, 미지정이면 PrintStringWithClass로 오류 출력
* [261001] WBP_Grid_Loot에 플레이어 인벤토리 아이템을 카테고리 구분 없이 표시, 입력은 차단
* [261002] 생성 시 PathHistoryVideo를 Image_PathHistory로 한 번 재생
* [261002] 영상은 CombatSystemWidgetController에서 맵별로 받아 InitializeResult에서 재생, 열기 실패 시 영상 URL 출력
* [261002] BP_Exit의 CreateWidget 경로에서도 재생되도록 InitializeResult를 PlayPathHistoryVideo로 바꾸고 NativeConstruct에서 호출
* [261015] 결과창(탈출 성공·실패)이 뜨면 설정된 탈출 INTERACT 퀘스트 완료 통지
* [261019] 총 소요시간(MM:SS)과 처치 수를 GameState에서 읽어 표시(ShowBattleStats)
* [261026] 전리품 그리드를 item_id 내림차순으로 정렬해 같은 아이템끼리 모음(KAN-1053)
* @date 2026-09-30
* @date 2026-10-01
* @date 2026-10-02
* @date 2026-10-15
* @date 2026-10-19
*/

// Fill out your copyright notice in the Description page of Project Settings.


#include "BattleResultActivatableWidget.h"

#include "Metropia/Tags/FMetropiaGameplayTags.h"

#include "AbilitySystemComponent.h"

#include "AbilitySystemBlueprintLibrary.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "FileMediaSource.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "ItemSubsystem/Inv_ItemSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Components/Combat/CombatDeathEffectController.h"
#include "Metropia/Components/UI/Combat/MetropiaCombatSystemWidgetController.h"
#include "Metropia/GameInstance/MetropiaQuestFunctionLibrary.h"
#include "Metropia/GameInstance/MetropiaWidgetFunctionLibrary.h"
#include "Metropia/GameInstance/SubSystem/MeropiaCookingIngredientStockSubsystem.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Metropia/Quest/MetropiaQuestSettings.h"
#include "Metropia/UI/Common/Button/MetropiaButton.h"
#include "Metropia/UI/Common/Media/MetropiaMediaImage.h"
#include "Widgets/Inventory/Spatial/Inv_InventoryGrid.h"

void UBattleResultActivatableWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	WBP_Button_Return->Button->OnClicked.AddDynamic(this, &ThisClass::HandleContinueButtonClicked);

	// 그리드는 스스로 인벤토리에 연결된다. 카테고리 제한을 풀고 설정한 태그로 필터링한다.
	WBP_Grid_Loot->SetItemTypeFilter(LootItemFilterTag);
	WBP_Grid_Loot->SetAcceptsAllItemCategories(true);
	WBP_Grid_Loot->SetSortByItemId(true);
	WBP_Grid_Loot->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UBattleResultActivatableWidget::NativeConstruct()
{
	// 블루프린트 구성 이벤트가 실행되기 전에 이번 결과를 기록한다.
	RecordBattleOutcome();
	Super::NativeConstruct();

	// 위젯을 만든 경로(ShowBattleResult의 AddWidget, BP_Exit의 CreateWidget)와 무관하게 화면에 구성될 때 한 번 재생한다.
	PlayPathHistoryVideo();
	ShowBattleStats();

	// 결과창이 떠 있는 동안 총/수류탄이 나가지 않게 막는다. ( 261016 : KAN-992 )
	SetBattleResultInputBlocked(true);
}

void UBattleResultActivatableWidget::NativeDestruct()
{
	// 결과창이 닫히면 반드시 풀어야 한다. 남겨 두면 다음 전투에서 아무 입력도 안 먹는다.
	SetBattleResultInputBlocked(false);

	Super::NativeDestruct();
}

void UBattleResultActivatableWidget::SetBattleResultInputBlocked(const bool bOpen)
{
	const APlayerController* PlayerController = GetOwningPlayer();
	UAbilitySystemComponent* AbilitySystemComponent =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(
			IsValid(PlayerController) ? PlayerController->GetPawn() : nullptr);

	if (!IsValid(AbilitySystemComponent))
	{
		return;
	}

	const FGameplayTag& BlockTag = FMetropiaGameplayTags::Get().State_BattleResultOpen;

	// 루스 태그를 쓴다. 이 태그는 어빌리티나 이펙트가 아니라 UI의 수명에 묶여 있다.
	if (bOpen)
	{
		AbilitySystemComponent->AddLooseGameplayTag(BlockTag);
	}
	else
	{
		// 개수로 관리되므로 켠 횟수만큼만 뺀다. 0 아래로 내려가지 않게 확인하고 뺀다.
		if (AbilitySystemComponent->HasMatchingGameplayTag(BlockTag))
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(BlockTag);
		}
	}
}

void UBattleResultActivatableWidget::RecordBattleOutcome()
{
	const APlayerController* PlayerController = GetOwningPlayer();
	const UCombatDeathEffectController* DeathEffectController = IsValid(PlayerController)
		? PlayerController->FindComponentByClass<UCombatDeathEffectController>() : nullptr;
	const bool bSucceeded = IsValid(DeathEffectController) && DeathEffectController->IsSuccessResultWidget(this);

	// 탈출 성공(BP_Exit·엘리베이터)과 실패(사망) 모두 던전을 마친 것으로 보고 탈출 퀘스트를 완료한다. 비활성 ID는 무시된다.
	for (const FName QuestId : GetDefault<UMetropiaQuestSettings>()->EscapeFinishedQuestIds)
	{
		UMetropiaQuestFunctionLibrary::SetQuestFinished(this, QuestId, true);
	}

	UGameInstance* GameInstance = GetGameInstance();
	UMeropiaCookingIngredientStockSubsystem* StockSubsystem = IsValid(GameInstance)
		? GameInstance->GetSubsystem<UMeropiaCookingIngredientStockSubsystem>() : nullptr;
	if (!IsValid(StockSubsystem))
	{
		return;
	}

	// 성공 판정이 불가능한 경우에도 이전 성공 기록을 남기지 않는다.
	StockSubsystem->SetLastBattleSucceeded(bSucceeded);
}

void UBattleResultActivatableWidget::PlayPathHistoryVideo()
{
	// 영상은 맵별로 전투 위젯 컨트롤러가 들고 있고, 성공/실패는 사망 연출 컨트롤러의 결과 위젯 클래스로 판별한다.
	const APlayerController* PlayerController = GetOwningPlayer();
	const UCombatDeathEffectController* DeathEffectController = IsValid(PlayerController)
		? PlayerController->FindComponentByClass<UCombatDeathEffectController>() : nullptr;
	const UMetropiaCombatSystemWidgetController* CombatWidgetController =
		UMetropiaWidgetFunctionLibrary::GetCombatWidgetControllerComponent(this);
	if (!IsValid(DeathEffectController) || !IsValid(CombatWidgetController))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this,
			TEXT("PlayPathHistoryVideo::DeathEffectController or CombatWidgetController Not Found!!"));
		return;
	}

	UFileMediaSource* PathHistoryVideo =
		CombatWidgetController->GetPathHistoryVideo(DeathEffectController->IsSuccessResultWidget(this));
	if (!IsValid(PathHistoryVideo))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("PlayPathHistoryVideo::PathHistoryVideo Not Set!!"));
		return;
	}

	if (!Image_PathHistory->PlayOnce(PathHistoryVideo))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this,
			FString::Printf(TEXT("PlayPathHistoryVideo::PathHistoryVideo Open Failed!! %s"), *PathHistoryVideo->GetUrl()));
	}
}

void UBattleResultActivatableWidget::ShowBattleStats()
{
	const AMetropiaDungeonGameState* GameState = GetWorld()->GetGameState<AMetropiaDungeonGameState>();
	if (!IsValid(GameState))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("ShowBattleStats::DungeonGameState Not Found!!"));
		return;
	}

	// 게임모드 타이머가 1초마다 올리는 경과 시간(초)이다. 이름과 달리 남은 시간이 아니다.
	const int32 TotalSeconds = FMath::Max(0, GameState->GetLeftBoardTime());
	TextBlock_TotalTime->SetText(FText::FromString(
		FString::Printf(TEXT("%02d:%02d"), TotalSeconds / 60, TotalSeconds % 60)));
	TextBlock_KillCount->SetText(FText::AsNumber(GameState->GetKillCount()));
}

void UBattleResultActivatableWidget::HandleContinueButtonClicked()
{
	if (ContinueLevel.IsNull())
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this, TEXT("ContinueButtonClicked::ContinueLevel Not Set!!"));
		return;
	}

	// 아이템 서브 시스템으로 갱신하기.
	UInv_InventoryComponent* InventoryComponent =
		UInv_InventoryStatics::GetInventoryComponent(GetOwningPlayer());
	UGameInstance* GameInstance = GetGameInstance();
	UInv_ItemSubsystem* ItemSubsystem = IsValid(GameInstance)
		? GameInstance->GetSubsystem<UInv_ItemSubsystem>() : nullptr;
	if (!IsValid(InventoryComponent) || !IsValid(ItemSubsystem))
	{
		UMetropiaWidgetFunctionLibrary::PrintStringWithClass(this,
			TEXT("ContinueButtonClicked::Inventory or ItemSubsystem Not Found!!"));
		return;
	}

	// 레벨을 떠나기 전에 현재 인벤토리의 매니페스트와 수량을 저장한다.
	ItemSubsystem->SyncFromInventoryComponent(InventoryComponent, true);
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, ContinueLevel, true);
}
