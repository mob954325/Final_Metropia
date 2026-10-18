/*
* [261013] 역명 위젯을 직접 렌더링하여 ScreenRT에 적용하고 에디터·게임 초기화 처리 추가
* @date 2026-10-13
*/

#include "MeropiaScreenDoorActor.h"

#include "RHI.h"
#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Curves/CurveFloat.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Slate/WidgetRenderer.h"
#include "UObject/ConstructorHelpers.h"

AMeropiaScreenDoorActor::AMeropiaScreenDoorActor()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FClassFinder<UUserWidget> StationWidgetClass(
		TEXT("/Game/Assets/Dungeon/Subway/UMG_ScreenDoor"));
	if (StationWidgetClass.Succeeded())
	{
		StationNameWidgetClass = StationWidgetClass.Class;
	}
}

void AMeropiaScreenDoorActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

#if WITH_EDITOR
	RefreshStationName();
#endif
}

void AMeropiaScreenDoorActor::BeginPlay()
{
	Super::BeginPlay();	

	// 패키징된 레벨 배치 액터에도 머티리얼 수집과 렌더링을 수행한다.
	RefreshStationName();

	EnsurePlayerTouchTrigger();
}

namespace
{
	const FName PlayerTouchTriggerTag(TEXT("PlayerTouchTrigger"));
}

void AMeropiaScreenDoorActor::EnsurePlayerTouchTrigger()
{
	if (IsValid(PlayerTouchTrigger))
	{
		return;
	}

	// BP에서 직접 배치한 트리거(태그)를 우선 사용한다.
	TArray<UPrimitiveComponent*> PrimitiveComponents;
	GetComponents(PrimitiveComponents);
	for (UPrimitiveComponent* Component : PrimitiveComponents)
	{
		if (IsValid(Component) && Component->ComponentHasTag(PlayerTouchTriggerTag))
		{
			PlayerTouchTrigger = Component;
			break;
		}
	}

	// 없으면 루트에 박스를 만든다.
	if (!IsValid(PlayerTouchTrigger))
	{
		UBoxComponent* Box = NewObject<UBoxComponent>(this, TEXT("PlayerTouchTriggerBox"));
		Box->SetBoxExtent(TouchTriggerExtent);
		Box->SetupAttachment(GetRootComponent());
		Box->SetRelativeLocation(TouchTriggerOffset);
		Box->RegisterComponent();
		PlayerTouchTrigger = Box;
	}

	PlayerTouchTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	PlayerTouchTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PlayerTouchTrigger->SetGenerateOverlapEvents(true);
	PlayerTouchTrigger->SetCollisionEnabled(bPlayerTouchTriggerEnabled ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	PlayerTouchTrigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &AMeropiaScreenDoorActor::OnPlayerTouchTriggerBeginOverlap);
}

void AMeropiaScreenDoorActor::SetPlayerTouchTriggerEnabled(bool bEnabled)
{
	bPlayerTouchTriggerEnabled = bEnabled;

	EnsurePlayerTouchTrigger();
	if (IsValid(PlayerTouchTrigger))
	{
		PlayerTouchTrigger->SetCollisionEnabled(bEnabled ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}
}

void AMeropiaScreenDoorActor::OnPlayerTouchTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!bPlayerTouchTriggerEnabled)
	{
		return;
	}

	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (IsValid(Pawn) && Pawn->IsPlayerControlled())
	{
		OnPlayerTouched.Broadcast(this);
	}
}

void AMeropiaScreenDoorActor::BeginDestroy()
{
	if (WidgetRenderer)
	{
		BeginCleanup(WidgetRenderer);
		WidgetRenderer = nullptr;
	}

	Super::BeginDestroy();
}

void AMeropiaScreenDoorActor::RefreshStationName()
{
	CollectStationMaterials();
	DrawStationNameToRenderTarget();
}

void AMeropiaScreenDoorActor::CollectStationMaterials()
{
	StationMaterials.Reset();

	TArray<UStaticMeshComponent*> MeshComponents;
	GetComponents(MeshComponents);

	for (UStaticMeshComponent* MeshComponent : MeshComponents)
	{
		for (int32 MaterialIndex = 0; MaterialIndex < MeshComponent->GetNumMaterials(); ++MaterialIndex)
		{
			UMaterialInterface* Material = MeshComponent->GetMaterial(MaterialIndex);
			UTexture* Texture = nullptr;
			if (!Material || !Material->GetTextureParameterValue(FMaterialParameterInfo(TEXT("ScreenRT")), Texture))
			{
				continue;
			}

			if (UMaterialInstanceDynamic* StationMaterial = MeshComponent->CreateDynamicMaterialInstance(MaterialIndex))
			{
				StationMaterials.AddUnique(StationMaterial);
			}
		}
	}
}

void AMeropiaScreenDoorActor::DrawStationNameToRenderTarget()
{
	if (StationMaterials.IsEmpty() || !StationNameWidgetClass
		|| StationRenderTargetSize.X <= 0 || StationRenderTargetSize.Y <= 0)
	{
		return;
	}

	if (!FApp::CanEverRender() || GUsingNullRHI || !FSlateApplication::IsInitialized())
	{
		return;
	}

	if (!StationNameWidget || StationNameWidget->GetClass() != StationNameWidgetClass)
	{
		StationNameWidget = CreateWidget<UUserWidget>(GetWorld(), StationNameWidgetClass);
	}

	if (!StationNameWidget)
	{
		return;
	}

	// 기존 UMG_ScreenDoor의 CommonTextBlock은 UTextBlock을 상속한다.
	if (UTextBlock* PrevText = Cast<UTextBlock>(StationNameWidget->GetWidgetFromName(TEXT("S_PrevSta"))))
	{
		PrevText->SetText(PrevName);
	}
	if (UTextBlock* CurrText = Cast<UTextBlock>(StationNameWidget->GetWidgetFromName(TEXT("S_ThisSta"))))
	{
		CurrText->SetText(CurrName);
	}
	if (UTextBlock* NextText = Cast<UTextBlock>(StationNameWidget->GetWidgetFromName(TEXT("S_NextSta"))))
	{
		NextText->SetText(NextName);
	}

	const FVector2D DrawSize(StationRenderTargetSize.X, StationRenderTargetSize.Y);
	if (!StationRenderTarget
		|| StationRenderTarget->SizeX != StationRenderTargetSize.X
		|| StationRenderTarget->SizeY != StationRenderTargetSize.Y)
	{
		StationRenderTarget = FWidgetRenderer::CreateTargetFor(DrawSize, TF_Bilinear, false);
	}

	if (!StationRenderTarget)
	{
		return;
	}

	if (!WidgetRenderer)
	{
		WidgetRenderer = new FWidgetRenderer(false);
	}

	WidgetRenderer->DrawWidget(StationRenderTarget, StationNameWidget->TakeWidget(), DrawSize, 0.f);
	for (const TObjectPtr<UMaterialInstanceDynamic>& StationMaterial : StationMaterials)
	{
		StationMaterial->SetTextureParameterValue(TEXT("ScreenRT"), StationRenderTarget);
	}
}

void AMeropiaScreenDoorActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AMeropiaScreenDoorActor::UpdateHighlightFade()
{
	if (!IsValid(CurrentHighlightMID) || !IsValid(HighlightCurve))
	{
		GetWorldTimerManager().ClearTimer(HighlightTimerHandle);
		return;
	}

	float MinTime = 0.0f;
	float MaxTime = 0.0f;
	HighlightCurve->GetTimeRange(MinTime, MaxTime);

	const float Elapsed = GetWorld()->GetTimeSeconds() - HighlightStartTime;
	const float Time = FMath::Clamp(Elapsed, MinTime, MaxTime);

	float Value = HighlightCurve->GetFloatValue(Time);

	if (!bHighlightFadeIn)
	{
		Value = 1.0f - Value;
	}

	CurrentHighlightMID->SetScalarParameterValue(
		HighlightParameterName,
		Value
	);

	if (Elapsed >= MaxTime)
	{
		GetWorldTimerManager().ClearTimer(HighlightTimerHandle);
	}
}

void AMeropiaScreenDoorActor::StartHighlightFade(UMaterialInstanceDynamic* TargetMID, bool bFadeIn)
{
	if (!IsValid(TargetMID) || !IsValid(HighlightCurve))
	{
		return;
	}

	CurrentHighlightMID = TargetMID;
	bHighlightFadeIn = bFadeIn;

	HighlightStartTime = GetWorld()->GetTimeSeconds();

	GetWorldTimerManager().ClearTimer(HighlightTimerHandle);

	GetWorldTimerManager().SetTimer(
		HighlightTimerHandle,
		this,
		&AMeropiaScreenDoorActor::UpdateHighlightFade,
		0.016f,
		true
	);
}
