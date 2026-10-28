/*
* [261022] 메뉴판 액터 C++ 클래스 추가 및 음식 게시판 위젯 RenderTarget 렌더링 구현
* [261022] RenderTarget을 에셋(RT_FoodBoard)으로 지정해 머티리얼이 직접 샘플링하도록 변경, 진단 코드 제거
* @date 2026-10-22
*/

#include "MetropiaMenuBoardActor.h"

#include "RHI.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Metropia/UI/Cooking/MetropiaFoodBoardWidget.h"
#include "Slate/WidgetRenderer.h"
#include "UObject/ConstructorHelpers.h"

AMetropiaMenuBoardActor::AMetropiaMenuBoardActor()
{
	PrimaryActorTick.bCanEverTick = false;

	// 기존 BP_MenuBoardActor와 같은 컴포넌트 이름을 유지해 레벨 배치 정보를 보존한다.
	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	SetRootComponent(SceneRoot);

	Menuboard = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Menuboard"));
	Menuboard->SetupAttachment(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MenuboardMesh(
		TEXT("/Game/Assets/Cooking/Menuboard"));
	if (MenuboardMesh.Succeeded())
	{
		Menuboard->SetStaticMesh(MenuboardMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FoodBoardMaterial(
		TEXT("/Game/Blueprints/Actor/Cooking/MenuBoard/M_MenuBoard_FoodBoard"));
	if (FoodBoardMaterial.Succeeded())
	{
		Menuboard->SetMaterial(0, FoodBoardMaterial.Object);
	}
}

void AMetropiaMenuBoardActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

#if WITH_EDITOR
	RefreshMenuBoard();
#endif
}

void AMetropiaMenuBoardActor::BeginPlay()
{
	Super::BeginPlay();

	// PIE 월드 복제 때 에디터 월드의 위젯 포인터가 따라오므로 비우고 새로 만든다.
	FoodBoardWidget = nullptr;

	// 패키징된 레벨 배치 액터에도 렌더링을 수행한다.
	RefreshMenuBoard();
}

void AMetropiaMenuBoardActor::BeginDestroy()
{
	if (WidgetRenderer)
	{
		BeginCleanup(WidgetRenderer);
		WidgetRenderer = nullptr;
	}

	Super::BeginDestroy();
}

void AMetropiaMenuBoardActor::RefreshMenuBoard()
{
	if (!FoodBoardWidgetClass || !FoodBoardRenderTarget
		|| FoodBoardRenderTarget->SizeX <= 0 || FoodBoardRenderTarget->SizeY <= 0)
	{
		return;
	}

	if (!FApp::CanEverRender() || GUsingNullRHI || !FSlateApplication::IsInitialized())
	{
		return;
	}

	if (!FoodBoardWidget || FoodBoardWidget->GetClass() != FoodBoardWidgetClass)
	{
		FoodBoardWidget = CreateWidget<UMetropiaFoodBoardWidget>(GetWorld(), FoodBoardWidgetClass);
	}

	if (!FoodBoardWidget)
	{
		return;
	}

	if (!WidgetRenderer)
	{
		WidgetRenderer = new FWidgetRenderer(false);
	}

	const FVector2D DrawSize(FoodBoardRenderTarget->SizeX, FoodBoardRenderTarget->SizeY);
	const TSharedRef<SWidget> BoardSlateWidget = FoodBoardWidget->TakeWidget();

	// ScaleBox 안의 AutoWrap 텍스트는 첫 Paint에서야 줄바꿈 폭이 정해져 Desired 높이가 어긋나므로 한 번 더 그린다.
	WidgetRenderer->DrawWidget(FoodBoardRenderTarget, BoardSlateWidget, DrawSize, 0.f);
	WidgetRenderer->DrawWidget(FoodBoardRenderTarget, BoardSlateWidget, DrawSize, 0.f);
}
