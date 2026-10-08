/*
* [261005] 미니맵 캡처 좌표 기준 플레이어 아이콘 회전 함수 추가
*/
// @date 2026-10-05
/**
 * @class 미니맵 위젯
 * @brief 멀티플레이어 환경에서 플레이어 아이콘 위젯을 추가하고 아이콘 위치를 업데이트 시키는 역할을 합니다.
 * @authors 강성근
 */

/* TODO::플레이어Pawn이 없을때 대응이 미흡함. 플레이어 목록에서 제거했다가 리스폰하면 추가하는 방법 생각해봐야할듯
 * PlayerIcon의 생명주기가 Pawn이랑 같이있는게 바람직하다. 현재는 PlayerState랑 같이있어서 바람직하지 않음.
 * 현재 구조는 Player만 추가되는걸 상정하고 만든 시스템임.
 * 자세한 요구사항은 TeachAgent/260513_1509_MinimapPawn생명주기설계.md 확인하기.
 * 현재는 프로토타입이 우선이라 생각함. 작업은 후순위
 */

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaWorldMinimapWidget.generated.h"

class UCanvasPanelSlot;
class UCanvasPanel;
class UImage;
class UBorder;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

USTRUCT()
struct FMinimapPlayerIconEntry
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UWidget> IconWidget;

	UPROPERTY()
	TObjectPtr<UCanvasPanelSlot> CanvasPanelSlot;
};

UCLASS()
class METROPIA_API UMetropiaWorldMinimapWidget : public UUserWidget
{
	GENERATED_BODY()
		
public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	// 변수
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PlayerIcon")
	TSubclassOf<UUserWidget> OtherPlayerIcon;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PlayerIcon")
	FVector2D OtherPlayerIconSize{32.0f, 32.0f};
	
	// 바인드 위젯
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UBorder> MinimapBorder;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UBorder> PlayerIconBorder;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UBorder> MinimapRenderedTexture;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UCanvasPanel> MinimapCanvas;
	
public:
	// 블루프린트 호출가능함수
	UFUNCTION(BlueprintCallable)
	void UpdateOtherPlayerLocation(const USceneCaptureComponent2D* CaptureComponent);

	UFUNCTION(BlueprintCallable)
	void SetRenderTargetTexture(UTextureRenderTarget2D* RenderTarget2D);
	
private:
	// Private 변수들
	UPROPERTY()
	TMap<TObjectPtr<APlayerState>, FMinimapPlayerIconEntry> PlayerIconMap;
	
	UPROPERTY()
	FAnchors OtherPlayerIconAnchors{0.5f, 0.5f, 0.5f, 0.5f};
private:
	UCanvasPanelSlot* AddPlayerIcon(const FVector2D& Size, const FAnchors& Anchors);
	
	void BindPlayerChangeEvents(AGameStateBase* GameStateBase);
	void UnBindPlayerChangeEvents(AGameStateBase* GameStateBase);
	void MoveToCanvasLocation(const FAnchors& Anchors, UCanvasPanelSlot* CanvasPanelSlot, const FVector2D& Position);
	bool TryProjectPawnToMinimap(const APawn* PlayerPawn, const USceneCaptureComponent2D* CaptureComponent, FVector2D& OutNDCPosition) const;
	void UpdatePlayerIconRotation(const APawn* PlayerPawn, const USceneCaptureComponent2D* CaptureComponent, UWidget* IconWidget) const;
	
	// 델리게이트 바인딩용 함수들
	UFUNCTION()
	void AssignPlayerStates(APlayerState* PlayerState, AGameStateBase* GameStateBase);
	UFUNCTION()
	void DeAssignPlayerStates();
	
	UFUNCTION()
	void OnPlayerAdd(APlayerState* PlayerState);
	
	UFUNCTION()
	void OnPlayerRemove(APlayerState* PlayerState);
	
	// Validation 함수
	bool IsValidPlayerIcon(APlayerState* PlayerState, const FMinimapPlayerIconEntry& IconEntry, APawn* PlayerPawn);
	void LogMinimapWarning(const FString& Message) const;
	
};
