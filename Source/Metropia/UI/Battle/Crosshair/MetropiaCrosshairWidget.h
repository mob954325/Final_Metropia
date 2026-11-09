/*
* [261105] 화면 위치 추종을 제거하고 소프트웨어 커서 위치 제어 사용
* @date 2026-11-05
* [261029] 정조준 상태에 맞춰 명중 위젯 회전
* [261029] 크로스헤어 명중 위젯 풀 추가
* @date 2026-10-29
*/
/*
* [260702] 마우스 추적 조준선 위젯 신규 작성
* [260702] 분산 조회 대상을 MetropiaWeaponSpreadAbility에서 MetropiaSpreadRangedAttack으로 변경
* [260703] SpreadRing을 상/하/좌/우 SpreadLine 4개로 교체, State.Aiming 엣지에서 Animation_Aim 정/역재생 추가
* [260703] 위젯 전체 스케일(CrosshairScale, 0~10 슬라이더)과 애니메이션 재생 속도(AnimSpeed) 변수 추가
* [260703] State.Aiming 틱 폴링을 ASC RegisterGameplayTagEvent 델리게이트 구독으로 전환
* [260703] 월드 투영 버전을 MetropiaRelibleCrosshairWidget으로 분리하고, PixelsPerSpreadDegree 수동 계수 방식으로 복원
* [260703] CrosshairScale 축소 시 SpreadLine 이동거리에 반비례 보정을 넣어 실제 벌어짐 픽셀을 유지
* [260706] 보정 기준을 프로퍼티 값에서 라인의 실제 누적 렌더 스케일로 확장 — 애니메이션 등 모든 스케일 변화량에 대응
* [260709] SpreadLine 4개 오프셋 방식을 단일 Canvas 리사이즈 방식으로 교체 (4라인 버전은 MetropiaCrosshairWidgetLegacy로 보존)
* [260709] 폰 교체 감지를 매 틱 ASC 재탐색에서 PlayerController::OnPossessedPawnChanged 델리게이트 구독으로 전환
* [260709] 반비례 보정 폭주(전체 배율 축소) 방지용 벌어짐 상한(MaxSpreadOffset)과, 매 틱 Slate 무효화를 줄이는 크기 변화 게이트 추가
* [260709] 조준선 아트를 무기별 크로스헤어 Fragment 아트 위젯으로 교체(Canvas_Spread에 호스팅). 중앙 도트도 아트 위젯이 담당하도록 Image_CenterDot 제거
* [260709] 아트 갱신을 매 틱 폴링에서 인벤토리 OnItemEquipped/OnItemUnequipped 델리게이트 구독으로 전환하고, Fragment를 PlayerController 인벤토리에서 직접 조회
* [260720] 메인(루트) 캔버스 중앙에 명중 이펙트 위젯을 붙이는 PlayHitEffect 추가
* [260812] 장전 등 외부에서 조준선 아트를 강제하는 SetArtWidgetOverrideClass/GetCurrentArtWidget 추가
* @date 2026-08-12
*/

/**
 * @class : 마우스 커서를 따라다니며 탄 분산도를 표현하는 조준선 위젯
 * @author : 강성근
 * @details :
 * 		- [261105] 위치는 소프트웨어 커서가 제어하며, 플레이어 컨트롤러가 단일 인스턴스를 소유한다.
 * 		- Canvas_Spread는 반드시 CanvasPanel 안의 자식이어야 하며(슬롯이 CanvasPanelSlot), 슬롯 정렬(0.5,0.5)로 두면
 * 		  중심을 기준으로 대칭 확장된다. 조준선 라인은 이 캔버스의 각 모서리/변에 앵커시켜 두면 캔버스가
 * 		  커질수록 센터에서 멀어진다.
 * 		- 분산각은 UMetropiaSpreadRangedAttack에서 읽으며, 해당 어빌리티가 없으면 기본 크기(BaseCanvasSize)로 표시한다.
 * 		  벌어짐은 PixelsPerSpreadDegree 계수로 튜닝하며, 캔버스는 각 변이 그만큼 밀려나도록 확장된다.
 * 		- 조준선 아트(도트/라인/링 등)는 이 위젯이 직접 배치하지 않고, Canvas_Spread에 호스팅한다. 
 * 		  아트 클래스는 장착 무기의 FInv_WeaponCrosshairFragment가
 * 		  지정하며, 없으면 DefaultCrosshairArtClass로 폴백한다.
 * 		- 아트 클래스 결정 순위는 SetArtWidgetOverrideClass로 넣은 강제 클래스 → 장착 무기 Fragment →
 * 		  DefaultCrosshairArtClass다. 장전 중 조준선 교체가 이 강제 클래스를 쓴다. nullptr을 넣으면
 * 		  이전 클래스를 따로 기억할 필요 없이 아래 두 단계로 자동 복원된다.
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "MetropiaCrosshairWidget.generated.h"

class APawn;
class APlayerController;
class UAbilitySystemComponent;
class UCanvasPanel;
class UInv_InventoryComponent;
class UInv_InventoryItem;
class UMetropiaRangedAttack;
class UMetropiaHitEffectWidget;
class UUserWidget;
class UWidgetAnimation;

UCLASS()
class METROPIA_API UMetropiaCrosshairWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 메인(루트) 캔버스 중앙에 히트 이펙트 위젯을 생성해 재생한다. CueNotify가 크로스헤어 명중 이펙트 표시에 호출한다.
	void PlayHitEffect(TSubclassOf<UUserWidget> InWidgetClass, FName InAnimationName);

	// 조준선 아트를 외부에서 일시적으로 강제한다. 장착 무기 Fragment와 DefaultCrosshairArtClass보다 우선한다.
	// nullptr을 넣으면 강제가 풀려 원래 순위(무기 Fragment → 기본 아트)로 되돌아간다.
	void SetArtWidgetOverrideClass(TSubclassOf<UUserWidget> InOverrideClass);

	// Canvas_Spread에 현재 호스팅 중인 아트 위젯. 아직 만들어지지 않았으면 nullptr.
	UUserWidget* GetCurrentArtWidget() const;

	// 분산도에 따라 크기가 늘고 주는 단일 스프레드 캔버스. CanvasPanel 안의 자식이어야 슬롯 리사이즈가 가능하다.
	// 조준선 아트 위젯은 이 캔버스에 앵커 (0,0)~(1,1)로 호스팅된다.
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UCanvasPanel> Canvas_Spread;

	// 무기에 크로스헤어 Fragment가 없을 때 쓰는 기본 조준선 아트 위젯 클래스.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Crosshair")
	TSubclassOf<UUserWidget> DefaultCrosshairArtClass = nullptr;

	// 분산 0일 때의 스프레드 캔버스 크기(px). 각 변이 여기서부터 벌어진다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Crosshair")
	FVector2D BaseCanvasSize = FVector2D(48.0f, 48.0f);

	// 분산 반각 1도당 캔버스의 각 변이 센터에서 멀어지는 거리(px). 캔버스 크기는 이 값의 2배씩 증가한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Crosshair", meta=(ClampMin="0"))
	float PixelsPerSpreadDegree = 12.0f;

	// 벌어짐 상한(px). 전체 배율을 크게 줄였을 때 반비례 보정으로 캔버스가 폭발적으로 커지는 것을 막는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Crosshair", meta=(ClampMin="0"))
	float MaxSpreadOffset = 256.0f;

	// 조준선 전체 크기 배율. 아트만 스케일되고, 벌어짐 거리는 반비례 보정되어 실제 픽셀을 유지한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Crosshair", meta=(ClampMin="0.1", ClampMax="10", UIMin="0.1", UIMax="10"))
	float CrosshairScale = 1.0f;

	// Animation_Aim 재생 속도 배율 (정/역재생 공통)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Crosshair", meta=(ClampMin="0.01"))
	float AnimSpeed = 1.0f;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

	// 에임 애니메이션
	// WBP에서 같은 이름의 위젯 애니메이션을 만들면 자동 바인딩된다. BindWidgetAnim은 Transient가 필수.
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Animation_Aim;

private:
	void UpdateSpreadCanvas();

	// 전체 배율(CrosshairScale)을 값이 바뀐 경우에만 SetRenderScale로 적용한다. 매 틱 Slate 무효화를 피한다.
	void ApplyCrosshairScaleIfChanged();

	// 원하는 아트 클래스(장착 무기 Fragment ?? DefaultCrosshairArtClass)가 현재 호스팅 클래스와 다를 때만
	// Canvas_Spread의 자식을 교체한다. 무기 장착/해제 이벤트에서 호출되며, 클래스가 같으면 조기 반환한다.
	void UpdateCrosshairArt();

	// 장착 무기의 FInv_WeaponCrosshairFragment가 지정한 아트 위젯 클래스. 없으면 nullptr (기본 아트 폴백).
	TSubclassOf<UUserWidget> GetEquippedCrosshairArtClass() const;

	// PlayerController 인벤토리의 OnItemEquipped/OnItemUnequipped에 1회 구독한다. 초기 아트도 여기서 1회 반영한다.
	void BindInventoryEquipEvents();

	// 무기 장착/해제 콜백. 아이템 종류와 무관하게 아트 클래스 변화만 UpdateCrosshairArt가 걸러 반영한다.
	UFUNCTION()
	void HandleEquippedItemChanged(UInv_InventoryItem* Item);

	// 캔버스에 실제 적용되는 누적 렌더 스케일(CrosshairScale + Animation_Aim이 바꾼 스케일 포함, DPI 제외)을 구한다.
	// [261105] 소프트웨어 커서 전환 후에는 Slate 누적 스케일을 그대로 사용해 실제 픽셀 벌어짐을 보정한다.
	// 지오메트리 미확보 시 CrosshairScale 프로퍼티로 폴백.
	float GetSpreadCompensationScale() const;

	UMetropiaRangedAttack* GetRangedAttackAbility();

	// 소유 PlayerController의 OnPossessedPawnChanged에 1회 바인딩한다. 이후 폰이 바뀔 때만 ASC 구독을 갱신한다.
	void BindPossessedPawnChanged();

	// 현재 소유 폰(PlayerController→PossessedPawn)의 ASC를 해석해, 이전 구독과 다르면 State.Aiming을 재구독한다.
	void RefreshAimSubscription();
	void UnregisterAimTagEvent();

	// OnPossessedPawnChanged 콜백. 폰 교체/리스폰 시 ASC 구독과 분산 어빌리티 캐시를 갱신한다.
	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	// State.Aiming 태그 카운트 변화 콜백. NewCount > 0 정재생, 0 역재생.
	void OnAimingTagChanged(const FGameplayTag Tag, int32 NewCount);
	void ApplyHitEffectAimRotation(bool bIsAiming);

	UPROPERTY(Transient)
	TMap<TSubclassOf<UUserWidget>, TObjectPtr<UMetropiaHitEffectWidget>> HitEffectPool;

	TWeakObjectPtr<UMetropiaRangedAttack> CachedRangedAttackAbility;
	TWeakObjectPtr<UAbilitySystemComponent> AimTagAbilitySystemComponent;
	FDelegateHandle AimTagDelegateHandle;

	// OnPossessedPawnChanged를 바인딩한 컨트롤러. NativeDestruct에서 해제하기 위해 보관한다.
	TWeakObjectPtr<APlayerController> BoundPawnChangeController;

	// 장착 이벤트를 구독한 인벤토리 컴포넌트. NativeDestruct에서 해제하기 위해 보관한다.
	TWeakObjectPtr<UInv_InventoryComponent> BoundInventoryComponent;

	// 현재 Canvas_Spread에 호스팅 중인 아트 위젯과 그 클래스. 클래스 변화 감지로 불필요한 재생성을 막는다.
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CurrentArtWidget;

	TSubclassOf<UUserWidget> CurrentArtClass = nullptr;

	// 마지막으로 SetRenderScale에 적용한 CrosshairScale. 변화 감지용(음수는 미적용 상태).
	float AppliedRenderScale = -1.0f;

	// 외부에서 강제한 아트 클래스. 유효하면 무기 Fragment/기본 아트보다 우선한다. (장전 중 조준선 교체용)
	TSubclassOf<UUserWidget> ArtWidgetOverrideClass = nullptr;
};
