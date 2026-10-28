/*
* [261014] PlayerState 대신 EnemyBase를 등록하고 생성/종료 및 스트리밍에 맞춰 아이콘 갱신
* [261014] 사망 상태인 적은 등록을 제외하고 갱신 시 아이콘 및 종료 이벤트 바인딩 제거
*/
// @date 2026-10-14
/*
* [261005] 플레이어 방향을 미니맵 캡처 좌표로 변환하여 본인 및 다른 플레이어 아이콘 회전 반영
*/
// @date 2026-10-05
#include "MetropiaWorldMinimapWidget.h"

#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Widget.h"
#include "Kismet/KismetSystemLibrary.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"

#include "Components/SceneCaptureComponent2D.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

// 다른 플레이어 아이콘을 Minimap의 캔버스에 추가하는 함수
// [261014] 기존 아이콘 클래스를 적 아이콘으로 재사용합니다.
UCanvasPanelSlot* UMetropiaWorldMinimapWidget::AddEnemyIcon(const FVector2D& Size, const FAnchors& Anchors)
{
	// UCanvasPanelSlot 생성실패시
	if (!MinimapCanvas)
	{
		LogMinimapWarning(TEXT("AddEnemyIcon : MinimapCanvas Is Null!!"));
		return nullptr;
	}

	if (!OtherPlayerIcon)
	{
		LogMinimapWarning(TEXT("AddEnemyIcon : Enemy Icon Class Is Null!!"));
		return nullptr;
	}
	
	// 있으면 캔버스에 추가
	if (UWidget* IconWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), OtherPlayerIcon))
	{
		UCanvasPanelSlot* CanvasPanelSlot = MinimapCanvas->AddChildToCanvas(IconWidget);
		if (CanvasPanelSlot)
		{
			CanvasPanelSlot->SetSize(Size);
			CanvasPanelSlot->SetAnchors(Anchors);
			CanvasPanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			IconWidget->SetVisibility(ESlateVisibility::Collapsed);
		}

		return CanvasPanelSlot;
	}
	
	LogMinimapWarning(TEXT("AddEnemyIcon : Icon Widget Create Failed!!"));
	return nullptr;
}

void UMetropiaWorldMinimapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	// PC 델리게이트에 초기화함수 바인드
	// PlayerState 변경 이벤트 바인딩
	// [261014] 위 초기화/이벤트 경로를 적 액터 탐색 및 생성 이벤트로 교체합니다.
	RegisterEnemies();
}

void UMetropiaWorldMinimapWidget::NativeDestruct()
{
	// 언바인드
	ClearEnemyIcons();
	
	Super::NativeDestruct();
}

// Canvas 좌표
void UMetropiaWorldMinimapWidget::MoveToCanvasLocation(const FAnchors& Anchors, UCanvasPanelSlot* CanvasPanelSlot, const FVector2D& Position)
{
	if (!MinimapCanvas)
	{
		LogMinimapWarning(TEXT("MoveToCanvasLocation : MinimapCanvas Is Null!!"));
		return;
	}

	if (!CanvasPanelSlot)
	{
		LogMinimapWarning(TEXT("MoveToCanvasLocation : CanvasPanelSlot Is Null!!"));
		return;
	}

	FVector2D CanvasSize = MinimapCanvas->GetCachedGeometry().GetLocalSize();
	if (CanvasSize.IsNearlyZero())
	{
		CanvasSize = MinimapCanvas->GetDesiredSize();
	}

	if (CanvasSize.X <= KINDA_SMALL_NUMBER || CanvasSize.Y <= KINDA_SMALL_NUMBER)
	{
		LogMinimapWarning(TEXT("MoveToCanvasLocation : Canvas Size Is Invalid!!"));
		return;
	}

	const FVector2D AnchorNormalized = (Anchors.Minimum + Anchors.Maximum) * 0.5f;
	const FVector2D AnchorPixel = AnchorNormalized * CanvasSize;

	// Clamp 하지 않고 NDC를 그대로 Canvas 픽셀 좌표로 변환
	const FVector2D TargetPixel
	{
		(Position.X * 0.5f + 0.5f) * CanvasSize.X,
		(-Position.Y * 0.5f + 0.5f) * CanvasSize.Y
	};

	const FVector2D SlotOffset = TargetPixel - AnchorPixel;

	CanvasPanelSlot->SetAnchors(Anchors);
	CanvasPanelSlot->SetPosition(SlotOffset);
}

void UMetropiaWorldMinimapWidget::UpdateOtherPlayerLocation(const USceneCaptureComponent2D* CaptureComponent)
{
	UpdateEnemyLocation(CaptureComponent);
}

void UMetropiaWorldMinimapWidget::UpdateEnemyLocation(const USceneCaptureComponent2D* CaptureComponent)
{
	if (!CaptureComponent)
	{
		LogMinimapWarning(TEXT("UpdateEnemyLocation : CaptureComponent Is Null!!"));
		return;
	}

	// Ortho 아니면 작동안시킬것임
	if (CaptureComponent->ProjectionType != ECameraProjectionMode::Orthographic)
	{
		LogMinimapWarning(TEXT("UpdateEnemyLocation : ProjectionType Is Not Orthographic!!"));
		return;
	}
	
	// 텍스쳐타겟 없으면 스킵
	if (!CaptureComponent->TextureTarget)
	{
		LogMinimapWarning(TEXT("UpdateEnemyLocation : TextureTarget Is Null!!"));
		return;
	}

	// 본인 아이콘도 다른 플레이어와 같은 캡처 기준으로 회전시킵니다.
	// [261014] 적 아이콘도 동일한 캡처 좌표 기준을 사용합니다.
	UpdatePlayerIconRotation(GetOwningPlayerPawn(), CaptureComponent, PlayerIconBorder);

	// TMap 돌면서 NDC 좌표 계산
	for (auto It = EnemyIconMap.CreateIterator(); It; ++It)
	{
		AMetropiaEnemyCharacterBase* Enemy = It.Key().Get();
		FMinimapPlayerIconEntry& IconEntry = It.Value();
		// 사망 상태와 생명 상태 중 먼저 복제된 값을 기준으로 시체 아이콘을 제거합니다.
		// 풀에서 쉬는 적(자폭 등으로 죽지 않고 돌아간 적)도 같이 제거합니다. ( 261022 )
		if (!IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->IsPooledIdle() ||
			Enemy->GetState() == EEnemyState::Dead || IMetropiaCombatInterface::Execute_IsDead(Enemy))
		{
			if (IsValid(Enemy))
			{
				Enemy->OnEndPlay.RemoveDynamic(this, &ThisClass::OnEnemyEndPlay);
			}
			if (IsValid(IconEntry.IconWidget))
			{
				IconEntry.IconWidget->RemoveFromParent();
			}
			It.RemoveCurrent();
			continue;
		}
		
		// Valid 체크
		if (!IsValidEnemyIcon(Enemy, IconEntry))
		{
			// 안보이게 숨김처리
			if (IsValid(IconEntry.IconWidget))
			{
				IconEntry.IconWidget->SetVisibility(ESlateVisibility::Collapsed);
			}
			
			continue;
		}

		FVector2D NDCPosition;
		if (!TryProjectPawnToMinimap(Enemy, CaptureComponent, NDCPosition))
		{
			IconEntry.IconWidget->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}

		// 화면밖인가?
		const bool bIsOutOfRange =
			NDCPosition.X < -1.25f || NDCPosition.X > 1.25f ||
			NDCPosition.Y < -1.25f || NDCPosition.Y > 1.25f;

		// 위젯 숨김 설정
		if (bIsOutOfRange)
		{
			IconEntry.IconWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			IconEntry.IconWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			MoveToCanvasLocation(OtherPlayerIconAnchors, IconEntry.CanvasPanelSlot, NDCPosition);
			UpdatePlayerIconRotation(Enemy, CaptureComponent, IconEntry.IconWidget);
		}
	}
}

void UMetropiaWorldMinimapWidget::SetRenderTargetTexture(UTextureRenderTarget2D* RenderTarget2D)
{
	// 널 확인
	if (!MinimapRenderedTexture)
	{
		LogMinimapWarning(TEXT("SetRenderTargetTexture : MinimapRenderedTexture Not Found!!"));
		return;
	}
	if (!RenderTarget2D)
	{
		LogMinimapWarning(TEXT("SetRenderTargetTexture : RenderTarget2D Is Null!!"));
		return;
	}
	
	// 렌더텍스쳐 바꿔끼우기
	if (UMaterialInstanceDynamic* DynamicMat = MinimapRenderedTexture->GetDynamicMaterial())
	{
		DynamicMat->SetTextureParameterValue(FName("RenderTexture"), Cast<UTexture>(RenderTarget2D));
	}
}

void UMetropiaWorldMinimapWidget::RegisterEnemies()
{
	ClearEnemyIcons();
	UWorld* World = GetWorld();
	if (!World)
	{
		LogMinimapWarning(TEXT("RegisterEnemies : World Is Null!!"));
		return;
	}
	
	// GameState 델리게이트 바인딩
	// [261014] GameState 대신 현재 월드의 적 생성 및 레벨 추가 이벤트를 구독합니다.
	RegisteredEnemyWorld = World;
	EnemySpawnedHandle = World->AddOnActorSpawnedHandler(
		FOnActorSpawned::FDelegate::CreateUObject(this, &ThisClass::HandleActorSpawned));
	LevelAddedHandle = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &ThisClass::HandleLevelAdded);
	EnemyActivatedHandle = AMetropiaEnemyCharacterBase::OnEnemyActivated().AddUObject(this, &ThisClass::HandleEnemyActivated);

	for (TActorIterator<AMetropiaEnemyCharacterBase> It(World); It; ++It)
	{
		RegisterEnemy(*It);
	}
}

/* 
 * 왜 초기화함수 따로 만들었냐? NativeConstruct도 있고! OnInitialized도 있고 어! 왜안써!
 * 암튼 여기에 있는 초기화, 시작함수들은 모두 현 로컬의 PlayerState가 형성안됐을때 부른다.
 * 근데 난 PlayerState로 본인캐릭터 구분을 함. 끄아악.
 * 그래서 PS가 준비됐을떄 초기화시키려고 Construct에 델리게이트만 바인딩하는거임
*/ 
// [261014] 위 주석은 이전 초기화 방식의 기록입니다. 적 등록은 PlayerState 준비 여부와 무관합니다.
void UMetropiaWorldMinimapWidget::ClearEnemyIcons()
{
	// 이벤트 언바인딩
	// GameState 델리게이트 언바인딩
	// [261014] 현재는 월드 이벤트와 각 적의 종료 이벤트를 해제합니다.
	if (UWorld* World = RegisteredEnemyWorld.Get())
	{
		if (EnemySpawnedHandle.IsValid())
		{
			World->RemoveOnActorSpawnedHandler(EnemySpawnedHandle);
		}
	}
	EnemySpawnedHandle.Reset();
	FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);
	LevelAddedHandle.Reset();
	AMetropiaEnemyCharacterBase::OnEnemyActivated().Remove(EnemyActivatedHandle);
	EnemyActivatedHandle.Reset();
	RegisteredEnemyWorld.Reset();

	for (auto& EnemyIconPair : EnemyIconMap)
	{
		if (AMetropiaEnemyCharacterBase* Enemy = EnemyIconPair.Key.Get())
		{
			Enemy->OnEndPlay.RemoveDynamic(this, &ThisClass::OnEnemyEndPlay);
		}
		if (IsValid(EnemyIconPair.Value.IconWidget))
		{
			EnemyIconPair.Value.IconWidget->RemoveFromParent();
		}
	}
	
	// 플레이어 TMap 초기화
	// 그냥 비워버리면 내용물은 GC가 알아서 삭제해주겠지? 위험한 생각인가
	// [261014] 적 TMap을 비우기 전에 실제 캔버스 아이콘과 바인딩도 제거합니다.
	EnemyIconMap.Empty();
}

void UMetropiaWorldMinimapWidget::RegisterEnemy(AMetropiaEnemyCharacterBase* Enemy)
{
	if (!IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->IsPooledIdle() ||
		Enemy->GetWorld() != RegisteredEnemyWorld.Get() ||
		Enemy->GetState() == EEnemyState::Dead || IMetropiaCombatInterface::Execute_IsDead(Enemy))
		return;
		
	// 포함중이면 무시
	const TWeakObjectPtr<AMetropiaEnemyCharacterBase> EnemyKey(Enemy);
	if (EnemyIconMap.Contains(EnemyKey))
		return;
	
	// 본인 PlayerState가 입력값과 같으면 무시
	// [261014] EnemyBase만 전달받으므로 PlayerState 비교가 필요하지 않습니다.
	
	// TMap에 추가
	// TMap에 플레이어 등록
	// [261014] 등록 키는 플레이어가 아닌 적 액터의 약한 참조입니다.
	if (UCanvasPanelSlot* EnemyIconSlot = AddEnemyIcon(OtherPlayerIconSize, OtherPlayerIconAnchors))
	{
		FMinimapPlayerIconEntry IconEntry;
		IconEntry.CanvasPanelSlot = EnemyIconSlot;
		IconEntry.IconWidget = EnemyIconSlot->GetContent();
		EnemyIconMap.Add(EnemyKey, IconEntry);
		Enemy->OnEndPlay.AddUniqueDynamic(this, &ThisClass::OnEnemyEndPlay);
	}
}

void UMetropiaWorldMinimapWidget::HandleActorSpawned(AActor* SpawnedActor)
{
	RegisterEnemy(Cast<AMetropiaEnemyCharacterBase>(SpawnedActor));
}

void UMetropiaWorldMinimapWidget::HandleEnemyActivated(AMetropiaEnemyCharacterBase* Enemy)
{
	RegisterEnemy(Enemy);
}

void UMetropiaWorldMinimapWidget::HandleLevelAdded(ULevel* Level, UWorld* World)
{
	if (!Level || World != RegisteredEnemyWorld.Get())
	{
		return;
	}

	// 스트리밍으로 추가된 레벨의 배치 적도 등록합니다.
	for (AActor* Actor : Level->Actors)
	{
		RegisterEnemy(Cast<AMetropiaEnemyCharacterBase>(Actor));
	}
}

void UMetropiaWorldMinimapWidget::OnEnemyEndPlay(AActor* EnemyActor, EEndPlayReason::Type EndPlayReason)
{
	AMetropiaEnemyCharacterBase* Enemy = Cast<AMetropiaEnemyCharacterBase>(EnemyActor);
	if (!Enemy)
		return;
	
	// 이 로컬에서 캐싱중인지 확인 -> 삭제
	const TWeakObjectPtr<AMetropiaEnemyCharacterBase> EnemyKey(Enemy);
	if (FMinimapPlayerIconEntry* IconEntry = EnemyIconMap.Find(EnemyKey))
	{
		if (IsValid(IconEntry->IconWidget))
		{
			IconEntry->IconWidget->RemoveFromParent();
		}
		EnemyIconMap.Remove(EnemyKey);
	}
	Enemy->OnEndPlay.RemoveDynamic(this, &ThisClass::OnEnemyEndPlay);
}

bool UMetropiaWorldMinimapWidget::TryProjectPawnToMinimap(const APawn* PlayerPawn, const USceneCaptureComponent2D* CaptureComponent,
	FVector2D& OutNDCPosition) const
{
	if (!PlayerPawn || !CaptureComponent || !CaptureComponent->TextureTarget)
	{
		return false;
	}

	const int32 TargetSizeX = CaptureComponent->TextureTarget->SizeX;
	const int32 TargetSizeY = CaptureComponent->TextureTarget->SizeY;
	if (TargetSizeX <= 0 || TargetSizeY <= 0)
	{
		return false;
	}

	const float AspectRatio = static_cast<float>(TargetSizeX) / static_cast<float>(TargetSizeY);
	const float HalfOrthoWidth = CaptureComponent->OrthoWidth * 0.5f;
	const float HalfOrthoHeight = HalfOrthoWidth / AspectRatio;
	if (HalfOrthoWidth <= KINDA_SMALL_NUMBER || HalfOrthoHeight <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	// 캡쳐 컴포넌트 기준 로컬 좌표를 NDC 비율로 변환합니다.
	const FVector RelativeLocation = CaptureComponent->GetComponentTransform().InverseTransformPosition(PlayerPawn->GetActorLocation());
	OutNDCPosition = FVector2D(RelativeLocation.Y / HalfOrthoWidth, RelativeLocation.Z / HalfOrthoHeight);
	return true;
}

void UMetropiaWorldMinimapWidget::UpdatePlayerIconRotation(const APawn* PlayerPawn,
	const USceneCaptureComponent2D* CaptureComponent, UWidget* IconWidget) const
{
	if (!IsValid(PlayerPawn) || !IsValid(CaptureComponent) || !IsValid(IconWidget) ||
		!CaptureComponent->TextureTarget || !MinimapCanvas)
	{
		return;
	}

	const int32 TargetSizeX = CaptureComponent->TextureTarget->SizeX;
	const int32 TargetSizeY = CaptureComponent->TextureTarget->SizeY;
	if (TargetSizeX <= 0 || TargetSizeY <= 0)
	{
		return;
	}

	FVector2D CanvasSize = MinimapCanvas->GetCachedGeometry().GetLocalSize();
	if (CanvasSize.IsNearlyZero())
	{
		CanvasSize = MinimapCanvas->GetDesiredSize();
	}
	if (CanvasSize.X <= KINDA_SMALL_NUMBER || CanvasSize.Y <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	// 위치 투영과 동일한 Y/ Z 축을 사용하고, 텍스처와 캔버스 종횡비도 반영합니다.
	const FVector LocalForward = CaptureComponent->GetComponentTransform().InverseTransformVectorNoScale(
		PlayerPawn->GetActorForwardVector());
	const float AspectRatio = static_cast<float>(TargetSizeX) / static_cast<float>(TargetSizeY);
	const FVector2D CanvasForward(LocalForward.Y * CanvasSize.X,
		-LocalForward.Z * AspectRatio * CanvasSize.Y);
	if (CanvasForward.IsNearlyZero())
	{
		return;
	}

	// 위를 향한 player_marker의 기본 방향에 맞춰 시계 방향 각도를 계산합니다.
	const float IconAngle = FMath::RadiansToDegrees(FMath::Atan2(CanvasForward.X, -CanvasForward.Y));
	IconWidget->SetRenderTransformAngle(IconAngle);
}

void UMetropiaWorldMinimapWidget::LogMinimapWarning(const FString& Message) const
{
	const FString OwnerName = GetOwningPlayer() ? GetOwningPlayer()->GetName() : TEXT("NoOwningPlayer");
	const FString LogMessage = FString::Printf(TEXT("%s::UMetropiaWorldMinimapWidget::%s"), *OwnerName, *Message);
	UKismetSystemLibrary::PrintString(GetWorld(), LogMessage);
	UE_LOG(LogTemp, Warning, TEXT("%s"), *LogMessage);
}

bool UMetropiaWorldMinimapWidget::IsValidEnemyIcon(const AMetropiaEnemyCharacterBase* Enemy, const FMinimapPlayerIconEntry& IconEntry)
{
	if (!IsValid(Enemy))
	{
		return false;
	}

	if (!IsValid(IconEntry.CanvasPanelSlot))
	{
		LogMinimapWarning(TEXT("UpdateEnemyLocation : CanvasPanelSlot Is Null!!"));
		return false;
	}

		
	if (!IsValid(IconEntry.IconWidget))
	{
		LogMinimapWarning(TEXT("UpdateEnemyLocation : IconWidget Is Null!!"));
		return false;
	}

		
	// Log 스팸을 막기위한 조치
	// LogMinimapWarning(TEXT("UpdateOtherPlayerLocation : PlayerPawn Is Null!!"));
	// [261014] 유효하지 않은 적은 위치 갱신에서 제거하며 반복 로그를 남기지 않습니다.
	
	// 정상
	return true;
}
