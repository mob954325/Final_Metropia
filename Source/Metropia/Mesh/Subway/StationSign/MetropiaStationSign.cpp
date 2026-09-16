/*
* [260729] BP(SCS)에서 만든 위젯 컴포넌트를 네이티브 포인터에 이름으로 연결하는 처리 추가
* [260729] 에디터 뷰포트에도 반영되도록 BeginPlay 대신 OnConstruction에서 처리
* [260729] 위젯 컴포넌트 3개를 UMetropiaStationName 1개로 대체. LineColor 주입과
*          RenderTarget 렌더링(StationRT 주입)을 OnConstruction에서 처리
* [260730] OnConstruction 시점에 Slate/RHI 미초기화로 StationRT 렌더가 조용히 스킵되어
*          표지판 텍스트가 검게 나오는 버그 수정. BeginPlay에서 한 번 더 그리도록 추가
* [260730] 패키징 빌드에서 역명이 안 보이는 문제 수정. BeginPlay에서 RT만 다시 그리면
*          SignMaterials가 비어 주입 대상이 없으므로 머티리얼 수집과 색 주입까지 함께 수행
* @date 2026-07-30
*/

#include "MetropiaStationSign.h"

#include "MetropiaStationName.h"
#include "RHI.h"
#include "Blueprint/UserWidget.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Slate/WidgetRenderer.h"

AMetropiaStationSign::AMetropiaStationSign()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AMetropiaStationSign::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

#if WITH_EDITOR
	CollectSignMaterials();
	ApplyLineColor();
	DrawStationNameToRenderTarget();
#endif
}

void AMetropiaStationSign::BeginPlay()
{
	Super::BeginPlay();

	CollectSignMaterials();
	ApplyLineColor();
	DrawStationNameToRenderTarget();
}

void AMetropiaStationSign::BeginDestroy()
{
	if (WidgetRenderer)
	{
		BeginCleanup(WidgetRenderer);
		WidgetRenderer = nullptr;
	}

	Super::BeginDestroy();
}

void AMetropiaStationSign::CollectSignMaterials()
{
	SignMaterials.Reset();

	TArray<UStaticMeshComponent*> MeshComponents;
	GetComponents(MeshComponents);

	for (UStaticMeshComponent* MeshComponent : MeshComponents)
	{
		// staSign, staSign_wing 둘 다 걸리도록 공통 접두사로 찾는다.
		// BP 컴포넌트 이름에는 접미사가 붙을 수 있어 완전 일치로는 못 찾는다.
		if (!MeshComponent->GetName().StartsWith(TEXT("staSign")))
		{
			continue;
		}

		const int32 MaterialCount = MeshComponent->GetNumMaterials();
		for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
		{
			if (UMaterialInstanceDynamic* SignMaterial = MeshComponent->CreateDynamicMaterialInstance(MaterialIndex))
			{
				SignMaterials.Add(SignMaterial);
			}
		}
	}
}

void AMetropiaStationSign::ApplyLineColor()
{
	// FColor는 sRGB이므로 FLinearColor 생성자로 변환해야 컬러 피커에서 고른 색과 결과가 맞는다.
	const FLinearColor LinearLineColor(LineColor);

	for (const TObjectPtr<UMaterialInstanceDynamic>& SignMaterial : SignMaterials)
	{
		SignMaterial->SetVectorParameterValue(TEXT("LineColor"), LinearLineColor);
	}
}

void AMetropiaStationSign::DrawStationNameToRenderTarget()
{
	if (!StationNameWidgetClass)
	{
		return;
	}

	if (StationRenderTargetSize.X <= 0 || StationRenderTargetSize.Y <= 0)
	{
		return;
	}

	// 데디케이티드 서버, 널 RHI, Slate 미초기화 환경에는 위젯 렌더러가 없다.
	if (!FApp::CanEverRender() || GUsingNullRHI || !FSlateApplication::IsInitialized())
	{
		return;
	}

	if (!StationNameWidget || StationNameWidget->GetClass() != StationNameWidgetClass)
	{
		StationNameWidget = CreateWidget<UMetropiaStationName>(GetWorld(), StationNameWidgetClass);
	}

	if (!StationNameWidget)
	{
		return;
	}

	StationNameWidget->SetCurrText(CurrName);
	StationNameWidget->SetPrevText(PrevName);
	StationNameWidget->SetNextText(NextName);

	const FVector2D DrawSize(StationRenderTargetSize.X, StationRenderTargetSize.Y);

	if (!StationRenderTarget
		|| StationRenderTarget->SizeX != StationRenderTargetSize.X
		|| StationRenderTarget->SizeY != StationRenderTargetSize.Y)
	{
		// bUseGammaCorrection=false는 선형 공간 RT를 만든다. 머티리얼에서 다시 감마를 풀지 않도록
		// FWidgetRenderer 생성자에도 같은 값을 넘겨야 한다.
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

	for (const TObjectPtr<UMaterialInstanceDynamic>& SignMaterial : SignMaterials)
	{
		SignMaterial->SetTextureParameterValue(TEXT("StationRT"), StationRenderTarget);
	}
}
