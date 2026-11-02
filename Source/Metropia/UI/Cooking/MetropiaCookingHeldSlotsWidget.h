/*
* [261028] 아이템 GameplayTag와 공통 DataAsset으로 주문·소지 슬롯 배경색 통일
* @date 2026-10-28
*/

/*
* [261026] 패널 크기를 74%로 축소(LayoutScale 0.6085 -> 0.45) (KAN-1064)
* [261021] 머리 위 재료 소지 패널(3칸) 칸 채움 애니메이션 (KAN-1021, KAN-1022, KAN-1023)
* @date 2026-10-21
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "Styling/SlateBrush.h"
#include "MetropiaCookingHeldSlotsWidget.generated.h"

class UTexture2D;
class UMetropiaItemBackgroundColorDataAsset;

// 패널에 넘기는 소지 아이템 하나. 소지 순서(먼저 집은 것부터)대로 넘긴다.
struct FMetropiaHeldSlotItem
{
	TWeakObjectPtr<const UObject> Key; // 같은 아이템인지 구분(아이템 액터)
	FGameplayTag ItemType;
	TObjectPtr<UTexture2D> Icon = nullptr;
};

/**
 * @class : 플레이어 머리 위 재료 소지 패널
 * @detail : 칸 1은 김 전용, 칸 2·3은 나머지 재료를 왼쪽부터 채운다. 이미 들고 있는 재료는 자리를 유지한다.
 * @detail : 비어 있는 칸 중 가장 왼쪽 칸(Active)의 점선 테두리가 시계 방향으로 회전해 "다음에 채울 칸"을 안내한다.
 *           나머지 빈 칸(Pending)은 점선이 멈춘 채 옅게, 채운 칸(Filled)은 실선 테두리와 불투명 아이콘으로 그린다.
 * @detail : 김밥(완성 음식)을 들면 패널을 숨기고 김밥 아이콘만 그린다.
 * @detail : 위젯 트리 없이 NativePaint에서 직접 그린다. 시간은 월드 시간 기준이라 일시정지하면 회전과 전환이 함께 멈춘다.
 *           기준 크기는 명세서(3202x1775 화면 기준 px)이고 LayoutScale을 곱해 쓴다.
 */
UCLASS()
class METROPIA_API UMetropiaCookingHeldSlotsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 소지 목록이 바뀔 때마다 부른다. 칸 상태를 다시 계산하고, 바뀐 칸에서만 연출을 시작한다.
	void SetHeldItems(const TArray<FMetropiaHeldSlotItem>& Items);

	void SetItemBackgroundColors(UMetropiaItemBackgroundColorDataAsset* InColors);

	// 위젯 컴포넌트 DrawSize로 쓸 패널 크기(LayoutScale 적용).
	FVector2D GetPanelSize() const;

	static constexpr int32 SlotCount = 3;

protected:
	virtual void NativeConstruct() override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	// ---- 칸 구분 ----
	// 칸 1에 들어가는 김 아이템 종류
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Rule")
	FGameplayTag NoriItemType;

	// 이 종류를 들면 패널을 숨기고 아이콘만 그린다(완성 김밥)
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Rule")
	FGameplayTag FoodRootItemType;

	// 칸 1이 비었을 때 그리는 반투명 김 아이콘의 원본 아이템(카탈로그 아이콘을 쓴다)
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Rule")
	TSoftClassPtr<AActor> NoriItemClass;

	// 김 아이템 아이콘을 못 찾았을 때 쓰는 대체 아이콘
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Rule")
	TObjectPtr<UTexture2D> GhostIconOverride;

	// ---- 에디터 조정값 (명세서 6장) ----
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float SlotDashLength = 14.f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float SlotDashGap = 9.f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float EmptyBorderWidth = 3.f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float FilledBorderWidth = 4.f;

	// 점선이 둘레를 따라 움직이는 속도(px/s, 시계 방향)
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float SlotDashSpeed = 90.f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	bool bRotateAllEmpty = false;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning", meta=(ClampMin="0", ClampMax="1"))
	float GhostAlpha = 0.33f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	bool bGhostPulse = false;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float FillFadeTime = 0.12f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float FillPopScale = 1.2f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float FillPopTime = 0.18f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float FillFlashTime = 0.15f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float NextActiveDelay = 0.08f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	float RemoveFadeTime = 0.1f;

	// 모션 감소: 회전하지 않고 Active 칸을 정지 점선 + 진한 테두리로 표시
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Tuning")
	bool bReduceMotion = false;

	// ---- 크기와 색 (명세서 7장, 3202x1775 기준 px) ----
	// 기준 px에 곱하는 배율. 명세서 화면 비율(1080/1775 = 0.6085)에서 74%로 줄였다. ( 261026 : KAN-1064 )
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Layout")
	float LayoutScale = 0.45f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Layout")
	FVector2D PanelSize = FVector2D(764.f, 253.f);

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Layout")
	float PanelInnerInset = 15.f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Layout")
	FVector2D SlotSize = FVector2D(169.f, 164.f);

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Layout")
	TArray<float> SlotOffsetX = { 62.f, 298.f, 540.f };

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Layout")
	float SlotOffsetY = 45.f;

	// 칸 크기 대비 아이콘 크기
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Layout")
	float IconFill = 0.78f;

	// 김밥만 들었을 때 아이콘 크기(칸 크기 대비)
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Layout")
	float FoodIconFill = 1.1f;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Color")
	FLinearColor PanelOuterColor = FLinearColor(FColor(170, 170, 170));

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Color")
	FLinearColor PanelInnerColor = FLinearColor(FColor(190, 190, 190));

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Color")
	TObjectPtr<UMetropiaItemBackgroundColorDataAsset> ItemBackgroundColors;

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Color")
	FLinearColor DashColor = FLinearColor(FColor(20, 20, 20));

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Color")
	FLinearColor FilledBorderColor = FLinearColor(FColor(60, 60, 60));

	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Color")
	FLinearColor FlashColor = FLinearColor(FColor(255, 214, 64));

	// 점선 진하기: 회전 중 / 회전 시작 대기 / Pending
	UPROPERTY(EditDefaultsOnly, Category="HeldSlots|Color")
	FVector ActiveWaitingPendingAlpha = FVector(1.f, 0.7f, 0.38f);

private:
	struct FSlotState
	{
		TWeakObjectPtr<const UObject> Key;
		FGameplayTag ItemType;
		FGameplayTag RemovedItemType;
		TObjectPtr<UTexture2D> Icon = nullptr;
		bool bNori = false;
		double FillTime = -1000.0;
		// 비워질 때 사라지는 아이콘
		TObjectPtr<UTexture2D> RemovedIcon = nullptr;
		double RemoveTime = -1000.0;
		bool bActive = false;
		double ActiveSince = -1000.0;
		bool IsFilled() const { return Key.IsValid() || Icon != nullptr; }
	};

	double GetNow() const;
	FLinearColor GetItemBackgroundColor(FGameplayTag ItemType) const;
	void RefreshActive(double Now, bool bDelay);
	void PaintSlot(int32 Index, const FGeometry& Geometry, FSlateWindowElementList& Out, int32 LayerId, double Now) const;
	void PaintDashedRect(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 LayerId, const FVector2D& Pos,
		const FVector2D& Size, float Thickness, float Phase, const FLinearColor& Color) const;
	void PaintIcon(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 LayerId, UTexture2D* Texture,
		const FVector2D& Center, float Size, float Alpha) const;
	void PaintBox(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 LayerId, const FVector2D& Pos,
		const FVector2D& Size, const FLinearColor& Color) const;
	void PaintSolidRect(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 LayerId, const FVector2D& Pos,
		const FVector2D& Size, float Thickness, const FLinearColor& Color) const;
	FVector2D SlotPos(int32 Index) const;

	FSlotState Slots[SlotCount];
	bool bInitialized = false;

	// 김밥 소지 중
	TObjectPtr<UTexture2D> FoodIcon = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> GhostIcon = nullptr;

	// 텍스처별 아이콘 브러시. 한 프레임에 여러 아이콘을 그리므로 브러시 하나를 바꿔 끼우지 않는다.
	mutable TMap<const UTexture2D*, FSlateBrush> IconBrushes;
};
