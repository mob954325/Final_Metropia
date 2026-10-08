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
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Game/Dungeon/MetropiaDungeonGameState.h"
#include "Metropia/Player/MetropiaPlayerController.h"

#include "Components/SceneCaptureComponent2D.h"
#include "GameFramework/Pawn.h"

// 다른 플레이어 아이콘을 Minimap의 캔버스에 추가하는 함수
UCanvasPanelSlot* UMetropiaWorldMinimapWidget::AddPlayerIcon(const FVector2D& Size, const FAnchors& Anchors)
{
	// UCanvasPanelSlot 생성실패시
	if (!MinimapCanvas)
	{
		LogMinimapWarning(TEXT("AddPlayerIcon : MinimapCanvas Is Null!!"));
		return nullptr;
	}

	if (!OtherPlayerIcon)
	{
		LogMinimapWarning(TEXT("AddPlayerIcon : OtherPlayerIcon Class Is Null!!"));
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
		}

		return CanvasPanelSlot;
	}
	
	LogMinimapWarning(TEXT("AddPlayerIcon : Icon Widget Create Failed!!"));
	return nullptr;
}

void UMetropiaWorldMinimapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	// PC 델리게이트에 초기화함수 바인드
	if (AMetropiaPlayerController* PC = Cast<AMetropiaPlayerController>(GetOwningPlayer()))
	{
		PC->OnLocalPlayerStateReady.AddDynamic(this, &UMetropiaWorldMinimapWidget::AssignPlayerStates);
		
		// PlayerState 변경 이벤트 바인딩
		BindPlayerChangeEvents(UGameplayStatics::GetGameState(GetWorld()));
	}
	else
	{
		LogMinimapWarning(TEXT("NativeConstruct : PlayerController Cast Failed!!"));
	}
}

void UMetropiaWorldMinimapWidget::NativeDestruct()
{
	// 언바인드
	DeAssignPlayerStates();
	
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
	if (!CaptureComponent)
	{
		LogMinimapWarning(TEXT("UpdateOtherPlayerLocation : CaptureComponent Is Null!!"));
		return;
	}

	// Ortho 아니면 작동안시킬것임
	if (CaptureComponent->ProjectionType != ECameraProjectionMode::Orthographic)
	{
		LogMinimapWarning(TEXT("UpdateOtherPlayerLocation : ProjectionType Is Not Orthographic!!"));
		return;
	}
	
	// 텍스쳐타겟 없으면 스킵
	if (!CaptureComponent->TextureTarget)
	{
		LogMinimapWarning(TEXT("UpdateOtherPlayerLocation : TextureTarget Is Null!!"));
		return;
	}

	// 본인 아이콘도 다른 플레이어와 같은 캡처 기준으로 회전시킵니다.
	UpdatePlayerIconRotation(GetOwningPlayerPawn(), CaptureComponent, PlayerIconBorder);

	// TMap 돌면서 NDC 좌표 계산
	for (TPair<TObjectPtr<APlayerState>, FMinimapPlayerIconEntry>& PlayerIconPair : PlayerIconMap)
	{
		APlayerState* PlayerState = PlayerIconPair.Key;
		FMinimapPlayerIconEntry& IconEntry = PlayerIconPair.Value;
		APawn* PlayerPawn = IsValid(PlayerState) ? PlayerState->GetPawn() : nullptr;
		
		// Valid 체크
		if (!IsValidPlayerIcon(PlayerState, IconEntry, PlayerPawn))
		{
			// 안보이게 숨김처리
			if (IsValid(IconEntry.IconWidget))
			{
				IconEntry.IconWidget->SetVisibility(ESlateVisibility::Collapsed);
			}
			
			continue;
		}

		FVector2D NDCPosition;
		if (!TryProjectPawnToMinimap(PlayerPawn, CaptureComponent, NDCPosition))
		{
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
			UpdatePlayerIconRotation(PlayerPawn, CaptureComponent, IconEntry.IconWidget);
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

void UMetropiaWorldMinimapWidget::BindPlayerChangeEvents(AGameStateBase* GameStateBase)
{
	if (!GameStateBase)
	{
		LogMinimapWarning(TEXT("BindPlayerChangeEvents : GameStateBase Is Null!!"));
		return;
	}
	
	// GameState 델리게이트 바인딩
	if (AMetropiaDungeonGameState* GS = Cast<AMetropiaDungeonGameState>(GameStateBase))
	{
		GS->OnPlayerStateAddedDelegate.AddDynamic(this, &UMetropiaWorldMinimapWidget::OnPlayerAdd);
		GS->OnPlayerStateRemovedDelegate.AddDynamic(this, &UMetropiaWorldMinimapWidget::OnPlayerRemove);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("UMetropiaWorldMinimapWidget::BindPlayerChangeEvents : GameState Cast Failed !!"));
	}
}

void UMetropiaWorldMinimapWidget::UnBindPlayerChangeEvents(AGameStateBase* GameStateBase)
{
	if (!GameStateBase)
	{
		LogMinimapWarning(TEXT("UnBindPlayerChangeEvents : GameStateBase Is Null!!"));
		return;
	}
	
	// GameState 델리게이트 언바인딩
	if (AMetropiaDungeonGameState* GS = Cast<AMetropiaDungeonGameState>(GameStateBase))
	{
		GS->OnPlayerStateAddedDelegate.RemoveDynamic(this, &UMetropiaWorldMinimapWidget::OnPlayerAdd);
		GS->OnPlayerStateRemovedDelegate.RemoveDynamic(this, &UMetropiaWorldMinimapWidget::OnPlayerRemove);
	}
}

/* 
 * 왜 초기화함수 따로 만들었냐? NativeConstruct도 있고! OnInitialized도 있고 어! 왜안써!
 * 암튼 여기에 있는 초기화, 시작함수들은 모두 현 로컬의 PlayerState가 형성안됐을때 부른다.
 * 근데 난 PlayerState로 본인캐릭터 구분을 함. 끄아악.
 * 그래서 PS가 준비됐을떄 초기화시키려고 Construct에 델리게이트만 바인딩하는거임
*/ 
void UMetropiaWorldMinimapWidget::AssignPlayerStates(APlayerState* PlayerState, AGameStateBase* GameStateBase)
{
	if (!PlayerState)
	{
		LogMinimapWarning(TEXT("AssignPlayerStates : PlayerState Is Null!!"));
		return;
	}
	
	if (!GameStateBase)
	{
		LogMinimapWarning(TEXT("AssignPlayerStates : GameStateBase Is Null!!"));
		return;
	}
	
	// TMap에 플레이어 등록
	for (const auto& player : GameStateBase->PlayerArray)
	{
		OnPlayerAdd(player);
	}
}

void UMetropiaWorldMinimapWidget::DeAssignPlayerStates()
{
	// 이벤트 언바인딩
	UnBindPlayerChangeEvents(UGameplayStatics::GetGameState(GetWorld()));
	
	// 플레이어 TMap 초기화
	// 그냥 비워버리면 내용물은 GC가 알아서 삭제해주겠지? 위험한 생각인가
	PlayerIconMap.Empty();
}

void UMetropiaWorldMinimapWidget::OnPlayerAdd(APlayerState* PlayerState)
{
	if (!PlayerState)
		return;
		
	// 포함중이면 무시
	if (PlayerIconMap.Contains(PlayerState))
		return;
	
	// 본인 PlayerState가 입력값과 같으면 무시
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (PlayerState == PC->PlayerState)
		{
			LogMinimapWarning(TEXT("OnPlayerAdd : Same Player Added!!"));
			return;
		}
	}
	
	// TMap에 추가
	if (UCanvasPanelSlot* PlayerIconSlot = AddPlayerIcon(OtherPlayerIconSize, OtherPlayerIconAnchors))
	{
		FMinimapPlayerIconEntry IconEntry;
		IconEntry.CanvasPanelSlot = PlayerIconSlot;
		IconEntry.IconWidget = PlayerIconSlot->GetContent();
		PlayerIconMap.Add(PlayerState, IconEntry);
	}
}

void UMetropiaWorldMinimapWidget::OnPlayerRemove(APlayerState* PlayerState)
{
	if (!PlayerState)
		return;
	
	// 이 로컬에서 캐싱중인지 확인 -> 삭제
	if (FMinimapPlayerIconEntry* IconEntry = PlayerIconMap.Find(PlayerState))
	{
		if (MinimapCanvas && IconEntry->IconWidget)
		{
			MinimapCanvas->RemoveChild(IconEntry->IconWidget);
		}
		PlayerIconMap.Remove(PlayerState);
	}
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

bool UMetropiaWorldMinimapWidget::IsValidPlayerIcon(APlayerState* PlayerState, const FMinimapPlayerIconEntry& IconEntry, APawn* PlayerPawn)
{
	if (!PlayerState)
	{
		LogMinimapWarning(TEXT("UpdateOtherPlayerLocation : PlayerState Is Null!!"));
		return false;
	}

	if (!IconEntry.CanvasPanelSlot)
	{
		LogMinimapWarning(TEXT("UpdateOtherPlayerLocation : CanvasPanelSlot Is Null!!"));
		return false;
	}

		
	if (!IconEntry.IconWidget)
	{
		LogMinimapWarning(TEXT("UpdateOtherPlayerLocation : IconWidget Is Null!!"));
		return false;
	}

		
	if (!PlayerPawn)
	{
		// Log 스팸을 막기위한 조치
		// LogMinimapWarning(TEXT("UpdateOtherPlayerLocation : PlayerPawn Is Null!!"));
		return false;
	}
	
	// 정상
	return true;
}
