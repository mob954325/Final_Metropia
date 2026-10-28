/*
* [261014] EnemyBase 초기 탐색 및 생성/종료 이벤트 기반 미니맵 아이콘 등록으로 변경
*/
// @date 2026-10-14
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
// [261014] 위 TODO는 이전 플레이어 등록 구조의 기록입니다. 현재는 적 액터의 생명주기에 맞춰 등록/제거합니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/EngineTypes.h"
#include "MetropiaWorldMinimapWidget.generated.h"

class UCanvasPanelSlot;
class UCanvasPanel;
class UImage;
class UBorder;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class AMetropiaEnemyCharacterBase;
class ULevel;
class UWorld;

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
	// 기존 블루프린트에 저장된 아이콘 설정을 적 아이콘으로 재사용합니다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EnemyIcon", meta=(DisplayName="Enemy Icon"))
	TSubclassOf<UUserWidget> OtherPlayerIcon;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EnemyIcon", meta=(DisplayName="Enemy Icon Size"))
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
	// 기존 블루프린트 호출을 유지하며, 내부에서는 적 위치를 갱신합니다.
	UFUNCTION(BlueprintCallable)
	void UpdateOtherPlayerLocation(const USceneCaptureComponent2D* CaptureComponent);

	UFUNCTION(BlueprintCallable, Category = "EnemyIcon")
	void UpdateEnemyLocation(const USceneCaptureComponent2D* CaptureComponent);

	UFUNCTION(BlueprintCallable)
	void SetRenderTargetTexture(UTextureRenderTarget2D* RenderTarget2D);
	
private:
	// Private 변수들
	UPROPERTY()
	TMap<TWeakObjectPtr<AMetropiaEnemyCharacterBase>, FMinimapPlayerIconEntry> EnemyIconMap;

	TWeakObjectPtr<UWorld> RegisteredEnemyWorld;
	FDelegateHandle EnemySpawnedHandle;
	FDelegateHandle LevelAddedHandle;
	// 풀에서 다시 나온 적은 스폰 이벤트가 없어 따로 듣는다. ( 261022 )
	FDelegateHandle EnemyActivatedHandle;
	
	UPROPERTY()
	FAnchors OtherPlayerIconAnchors{0.5f, 0.5f, 0.5f, 0.5f};
private:
	UCanvasPanelSlot* AddEnemyIcon(const FVector2D& Size, const FAnchors& Anchors);
	
	void RegisterEnemies();
	void ClearEnemyIcons();
	void RegisterEnemy(AMetropiaEnemyCharacterBase* Enemy);
	void HandleActorSpawned(AActor* SpawnedActor);
	void HandleEnemyActivated(AMetropiaEnemyCharacterBase* Enemy);
	void HandleLevelAdded(ULevel* Level, UWorld* World);
	void MoveToCanvasLocation(const FAnchors& Anchors, UCanvasPanelSlot* CanvasPanelSlot, const FVector2D& Position);
	bool TryProjectPawnToMinimap(const APawn* PlayerPawn, const USceneCaptureComponent2D* CaptureComponent, FVector2D& OutNDCPosition) const;
	void UpdatePlayerIconRotation(const APawn* PlayerPawn, const USceneCaptureComponent2D* CaptureComponent, UWidget* IconWidget) const;
	
	// 델리게이트 바인딩용 함수들
	UFUNCTION()
	void OnEnemyEndPlay(AActor* EnemyActor, EEndPlayReason::Type EndPlayReason);
	
	// Validation 함수
	bool IsValidEnemyIcon(const AMetropiaEnemyCharacterBase* Enemy, const FMinimapPlayerIconEntry& IconEntry);
	void LogMinimapWarning(const FString& Message) const;
	
};
