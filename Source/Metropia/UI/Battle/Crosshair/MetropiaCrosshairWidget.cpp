/*
* [261030] 무기와 일반 및 특수 사격 전환에 맞춰 분산 참조 갱신
* @date 2026-10-30
*/
/*
* [261029] 같은 명중 위젯은 중단하지 않고 애니메이션을 처음부터 재생
* [261029] 정조준 상태에서 명중 위젯을 추가 회전
* [261029] 새 명중마다 풀 위젯 연출을 처음부터 재생
* [261029] 명중 위젯을 종류별로 풀링하고 하나만 표시
* @date 2026-10-29
*/
/*
* [260812] 장전 등 외부에서 조준선 아트를 강제하는 SetArtWidgetOverrideClass/GetCurrentArtWidget 추가
*/

#include "MetropiaCrosshairWidget.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Metropia/AbilitySystem/Ability/MetropiaRangedAttack.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/UI/Battle/HitEffect/MetropiaHitEffectWidget.h"

void UMetropiaCrosshairWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 조준선이 마우스 클릭을 가로채지 않도록 한다
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UMetropiaCrosshairWidget::PlayHitEffect(TSubclassOf<UUserWidget> InWidgetClass, FName InAnimationName)
{
	if (!InWidgetClass)
	{
		return;
	}

	// WBP_Crosshair의 메인(루트) 캔버스에 자식으로 붙인다.
	UCanvasPanel* MainCanvas = Cast<UCanvasPanel>(GetRootWidget());
	if (!IsValid(MainCanvas))
	{
		return;
	}

	for (const auto& Entry : HitEffectPool)
	{
		if (Entry.Key != InWidgetClass && IsValid(Entry.Value))
		{
			Entry.Value->StopPooledHitEffect();
		}
	}

	TObjectPtr<UMetropiaHitEffectWidget>& HitEffectWidget = HitEffectPool.FindOrAdd(InWidgetClass);
	if (!IsValid(HitEffectWidget))
	{
		HitEffectWidget = CreateWidget<UMetropiaHitEffectWidget>(GetOwningPlayer(), InWidgetClass);
		if (!IsValid(HitEffectWidget))
		{
			return;
		}
		HitEffectWidget->SetPooled(true);
		if (UCanvasPanelSlot* HitEffectSlot = MainCanvas->AddChildToCanvas(HitEffectWidget))
		{
			HitEffectSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			HitEffectSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			HitEffectSlot->SetAutoSize(true);
			HitEffectSlot->SetPosition(FVector2D::ZeroVector);
		}
	}
	const UAbilitySystemComponent* AimASC = AimTagAbilitySystemComponent.Get();
	HitEffectWidget->SetRenderTransformAngle(AimASC && AimASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Aiming) ? 45.0f : 0.0f);
	HitEffectWidget->PlayPooledHitEffect();
}

void UMetropiaCrosshairWidget::SetArtWidgetOverrideClass(TSubclassOf<UUserWidget> InOverrideClass)
{
	if (ArtWidgetOverrideClass == InOverrideClass)
	{
		return;
	}

	ArtWidgetOverrideClass = InOverrideClass;

	// 실제로 호스팅 클래스가 바뀌는지는 UpdateCrosshairArt가 CurrentArtClass와 비교해 다시 걸러낸다.
	UpdateCrosshairArt();
}

UUserWidget* UMetropiaCrosshairWidget::GetCurrentArtWidget() const
{
	return CurrentArtWidget;
}

void UMetropiaCrosshairWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너 프리뷰에서도 전체 배율이 보이도록 여기서 적용한다
	ApplyCrosshairScaleIfChanged();
}

void UMetropiaCrosshairWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 폰 교체 감지는 매 틱 폴링이 아니라 OnPossessedPawnChanged 델리게이트로 처리한다.
	BindPossessedPawnChanged();

	// 아트 교체는 매 틱이 아니라 무기 장착/해제 이벤트로 처리한다. 최초 아트도 이 안에서 1회 반영한다.
	BindInventoryEquipEvents();
}

void UMetropiaCrosshairWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdatePosition();
	UpdateSpreadCanvas();

	// 전체 배율은 값이 바뀐 경우에만 적용한다 (BP 런타임 변경 포함). 매 틱 SetRenderScale 무효화를 피한다.
	ApplyCrosshairScaleIfChanged();
}

void UMetropiaCrosshairWidget::NativeDestruct()
{
	UnregisterAimTagEvent();

	if (APlayerController* PlayerController = BoundPawnChangeController.Get())
	{
		PlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &UMetropiaCrosshairWidget::HandlePossessedPawnChanged);
	}
	BoundPawnChangeController.Reset();

	if (UInv_InventoryComponent* InventoryComponent = BoundInventoryComponent.Get())
	{
		InventoryComponent->OnItemEquipped.RemoveDynamic(this, &UMetropiaCrosshairWidget::HandleEquippedItemChanged);
		InventoryComponent->OnItemUnequipped.RemoveDynamic(this, &UMetropiaCrosshairWidget::HandleEquippedItemChanged);
	}
	BoundInventoryComponent.Reset();

	Super::NativeDestruct();
}

void UMetropiaCrosshairWidget::ApplyCrosshairScaleIfChanged()
{
	if (FMath::IsNearlyEqual(AppliedRenderScale, CrosshairScale))
	{
		return;
	}

	SetRenderScale(FVector2D(CrosshairScale, CrosshairScale));
	AppliedRenderScale = CrosshairScale;
}

void UMetropiaCrosshairWidget::UpdatePosition()
{
	APlayerController* PlayerController = GetOwningPlayer();
	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!IsValid(PlayerController) || !PlayerController->GetMousePosition(MouseX, MouseY))
	{
		SetRenderOpacity(0.0f);
		return;
	}

	SetRenderOpacity(1.0f);

	// 마우스 좌표(픽셀)를 DPI 스케일을 반영한 UMG 좌표로 변환해 위젯을 이동시킨다
	const float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
	if (ViewportScale <= 0.0f)
	{
		return;
	}

	SetRenderTranslation(FVector2D(MouseX, MouseY) / ViewportScale);
}

void UMetropiaCrosshairWidget::UpdateSpreadCanvas()
{
	UCanvasPanelSlot* CanvasSlot = IsValid(Canvas_Spread) ? Cast<UCanvasPanelSlot>(Canvas_Spread->Slot) : nullptr;
	if (!CanvasSlot)
	{
		return;
	}

	float SpreadAngle = 0.0f;
	if (const UMetropiaRangedAttack* RangedAttack = GetRangedAttackAbility())
	{
		SpreadAngle = RangedAttack->GetCurrentSpreadAngle();
	}

	// 각 변이 센터에서 밀려날 거리. 상위 렌더 스케일이 캔버스까지 함께 줄이므로,
	// 실제 누적 스케일로 반비례 보정해 벌어짐 픽셀을 유지한다.
	float Offset = PixelsPerSpreadDegree * SpreadAngle;
	const float CompensationScale = GetSpreadCompensationScale();
	if (CompensationScale > KINDA_SMALL_NUMBER)
	{
		Offset /= CompensationScale;
	}

	// 전체 배율을 크게 줄이면 보정 분모가 0에 가까워져 Offset이 폭발한다. 상한으로 캔버스 과대화를 막는다.
	Offset = FMath::Clamp(Offset, 0.0f, MaxSpreadOffset);

	// 캔버스는 좌우/상하 양변이 각각 Offset씩 벌어지므로 기본 크기에 2*Offset을 더한다.
	const FVector2D NewSize = BaseCanvasSize + FVector2D(2.0f * Offset, 2.0f * Offset);

	// 미세 변화까지 매 틱 반영하면 Slate 무효화가 반복되고 크기가 요동친다. 허용 오차 이상 변할 때만 적용한다.
	constexpr float SizeUpdateTolerance = 0.5f;
	if (!NewSize.Equals(CanvasSlot->GetSize(), SizeUpdateTolerance))
	{
		CanvasSlot->SetSize(NewSize);
	}
}

void UMetropiaCrosshairWidget::UpdateCrosshairArt()
{
	if (!IsValid(Canvas_Spread))
	{
		return;
	}

	// 외부 강제 아트(장전 등)가 최우선이다. 그다음 장착 무기 Fragment, 마지막으로 기본 아트로 폴백한다.
	TSubclassOf<UUserWidget> DesiredArtClass = ArtWidgetOverrideClass;
	if (!DesiredArtClass)
	{
		DesiredArtClass = GetEquippedCrosshairArtClass();
	}
	if (!DesiredArtClass)
	{
		DesiredArtClass = DefaultCrosshairArtClass;
	}

	// 이미 원하는 클래스를 호스팅 중이면 재생성하지 않는다. 무기 교체 등 클래스가 바뀔 때만 아래로 진행한다.
	if (DesiredArtClass == CurrentArtClass)
	{
		return;
	}

	Canvas_Spread->ClearChildren();
	CurrentArtWidget = nullptr;

	if (!DesiredArtClass)
	{
		CurrentArtClass = nullptr;
		return;
	}

	UUserWidget* ArtWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), DesiredArtClass);
	if (!ArtWidget)
	{
		// 오너 플레이어 미확보 등으로 생성 실패 시, 다음 틱에 다시 시도하도록 현재 클래스를 비운다.
		CurrentArtClass = nullptr;
		return;
	}

	// 아트 위젯이 스프레드 캔버스를 꽉 채우도록 앵커 (0,0)~(1,1)로 붙인다.
	if (UCanvasPanelSlot* ArtSlot = Canvas_Spread->AddChildToCanvas(ArtWidget))
	{
		ArtSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		ArtSlot->SetOffsets(FMargin(0.0f));
	}

	CurrentArtWidget = ArtWidget;
	CurrentArtClass = DesiredArtClass;
}

TSubclassOf<UUserWidget> UMetropiaCrosshairWidget::GetEquippedCrosshairArtClass() const
{
	// 인벤토리는 폰이 아닌 컨트롤러에 있으므로, 구독해 둔 컴포넌트에서 장착 무기를 훑는다. 장착 아이템은 소수라 스캔 비용 무시 가능.
	const UInv_InventoryComponent* InventoryComponent = BoundInventoryComponent.Get();
	if (!IsValid(InventoryComponent))
	{
		return nullptr;
	}

	for (const UInv_InventoryItem* EquippedItem : InventoryComponent->GetEquippedItems())
	{
		if (!IsValid(EquippedItem))
		{
			continue;
		}

		if (const FInv_WeaponCrosshairFragment* CrosshairFragment = EquippedItem->GetItemManifest().GetFragmentOfType<FInv_WeaponCrosshairFragment>())
		{
			return CrosshairFragment->GetCrosshairArtClass();
		}
	}

	return nullptr;
}

void UMetropiaCrosshairWidget::BindInventoryEquipEvents()
{
	const AMetropiaPlayerController* PlayerController = Cast<AMetropiaPlayerController>(GetOwningPlayer());
	UInv_InventoryComponent* InventoryComponent = IsValid(PlayerController) ? PlayerController->GetPlayerInventoryComponent() : nullptr;
	if (!IsValid(InventoryComponent))
	{
		return;
	}

	InventoryComponent->OnItemEquipped.AddUniqueDynamic(this, &UMetropiaCrosshairWidget::HandleEquippedItemChanged);
	InventoryComponent->OnItemUnequipped.AddUniqueDynamic(this, &UMetropiaCrosshairWidget::HandleEquippedItemChanged);
	BoundInventoryComponent = InventoryComponent;

	// 위젯 생성 시점에 이미 무기가 장착돼 있으면 델리게이트가 소급 발동하지 않으므로, 최초 1회 직접 반영한다.
	UpdateCrosshairArt();
}

void UMetropiaCrosshairWidget::HandleEquippedItemChanged(UInv_InventoryItem* Item)
{
	CachedRangedAttackAbility.Reset();
	UpdateCrosshairArt();
}

float UMetropiaCrosshairWidget::GetSpreadCompensationScale() const
{
	if (!IsValid(Canvas_Spread))
	{
		return CrosshairScale;
	}

	// 누적 렌더 변환으로 단위 벡터를 변환해 실제 스케일 크기를 얻는다.
	// CrosshairScale은 물론 Animation_Aim이 바꾼 중간 컨테이너 스케일·회전까지 포함된다 (회전은 길이 불변).
	const FVector2D TransformedUnit = Canvas_Spread->GetCachedGeometry().GetAccumulatedRenderTransform().TransformVector(FVector2D(1.0f, 0.0f));
	const float AccumulatedScale = TransformedUnit.Size();

	// 지오메트리에는 DPI(뷰포트) 스케일이 포함되어 있으므로 나눠서 기존 단위 규약을 유지한다
	const float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
	if (AccumulatedScale <= KINDA_SMALL_NUMBER || ViewportScale <= 0.0f)
	{
		// 첫 페인트 전 등 지오메트리 미확보 시 프로퍼티 값으로 폴백
		return CrosshairScale;
	}

	return AccumulatedScale / ViewportScale;
}

UMetropiaRangedAttack* UMetropiaCrosshairWidget::GetRangedAttackAbility()
{
	// 일반/특수 사격 전환과 사격 종료 후 회복까지 반영하도록 다시 선택한다.

	// 폰 리스폰 등으로 캐시가 무효화되면 다시 찾는다. 원거리 공격 어빌리티가 없으면 nullptr 유지.
	CachedRangedAttackAbility = UMetropiaRangedAttack::FindOnActor(GetOwningPlayerPawn());
	return CachedRangedAttackAbility.Get();
}

void UMetropiaCrosshairWidget::BindPossessedPawnChanged()
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController))
	{
		return;
	}

	PlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &UMetropiaCrosshairWidget::HandlePossessedPawnChanged);
	BoundPawnChangeController = PlayerController;

	// 위젯 생성 시점에 이미 폰이 빙의돼 있으면 델리게이트가 소급 발동하지 않으므로, 최초 1회 직접 구독한다.
	RefreshAimSubscription();
}

void UMetropiaCrosshairWidget::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	// 폰이 바뀌었으니 원거리 공격 어빌리티 캐시도 무효화해 새 폰 것으로 다시 찾게 한다.
	CachedRangedAttackAbility.Reset();
	RefreshAimSubscription();
}

void UMetropiaCrosshairWidget::RefreshAimSubscription()
{
	// 실제 소유 폰(PlayerController→PossessedPawn)의 ASC를 해석한다.
	// IsValid만 보면 폰이 교체돼도 이전 ASC가 아직 살아있는 동안 재구독을 놓치므로, 캐시와 동일한지 비교한다.
	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwningPlayerPawn());

	// 이미 현재 ASC에 구독 중이면(둘 다 null 포함) 아무것도 하지 않는다.
	if (AbilitySystemComponent == AimTagAbilitySystemComponent.Get())
	{
		return;
	}

	// ASC가 바뀌었으면(폰 교체/리스폰, 또는 폰 상실) 기존 구독을 먼저 해제한다.
	UnregisterAimTagEvent();

	if (!IsValid(AbilitySystemComponent))
	{
		return;
	}

	AimTagDelegateHandle = AbilitySystemComponent->RegisterGameplayTagEvent(
		FMetropiaGameplayTags::Get().State_Aiming,
		EGameplayTagEventType::NewOrRemoved).AddUObject(this, &UMetropiaCrosshairWidget::OnAimingTagChanged);
	AimTagAbilitySystemComponent = AbilitySystemComponent;
}

void UMetropiaCrosshairWidget::UnregisterAimTagEvent()
{
	if (UAbilitySystemComponent* AbilitySystemComponent = AimTagAbilitySystemComponent.Get())
	{
		AbilitySystemComponent->UnregisterGameplayTagEvent(
			AimTagDelegateHandle,
			FMetropiaGameplayTags::Get().State_Aiming,
			EGameplayTagEventType::NewOrRemoved);
	}

	AimTagAbilitySystemComponent.Reset();
	AimTagDelegateHandle.Reset();
	ApplyHitEffectAimRotation(false);
}

void UMetropiaCrosshairWidget::ApplyHitEffectAimRotation(bool bIsAiming)
{
	for (const auto& Entry : HitEffectPool)
	{
		if (IsValid(Entry.Value))
		{
			Entry.Value->SetRenderTransformAngle(bIsAiming ? 45.0f : 0.0f);
		}
	}
}

void UMetropiaCrosshairWidget::OnAimingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	ApplyHitEffectAimRotation(NewCount > 0);
	if (!Animation_Aim)
	{
		return;
	}

	// 조준 시작 시 1회 정재생(루프 없음), 해제 시 역재생. 재생 중 전환하면 현재 위치에서 방향만 바뀐다.
	if (NewCount > 0)
	{
		PlayAnimationForward(Animation_Aim, AnimSpeed);
	}
	else
	{
		PlayAnimationReverse(Animation_Aim, AnimSpeed);
	}
}
