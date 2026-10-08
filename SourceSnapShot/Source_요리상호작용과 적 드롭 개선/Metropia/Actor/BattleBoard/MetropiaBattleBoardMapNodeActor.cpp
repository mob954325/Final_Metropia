#include "MetropiaBattleBoardMapNodeActor.h"

#include "MetropiaBattleBoardPlatformActor.h"
#include "Components/TextBlock.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Metropia/UI/Battle/Board/BattleBoardActorWidget.h"

AMetropiaBattleBoardMapNodeActor::AMetropiaBattleBoardMapNodeActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	rootScene = CreateDefaultSubobject<USceneComponent>(FName("rootScene"));
	RootComponent = rootScene;
	
	mesh = CreateDefaultSubobject<UStaticMeshComponent>(FName("Mesh"));
	mesh->SetupAttachment(RootComponent);
	
	highlightMesh = CreateDefaultSubobject<UStaticMeshComponent>(FName("HighlightMesh"));
	highlightMesh->SetupAttachment(RootComponent);
	
	BattleBoardActorWidget = CreateDefaultSubobject<UWidgetComponent>(FName("WidgetComponent"));
	BattleBoardActorWidget->SetupAttachment(RootComponent);
}

void AMetropiaBattleBoardMapNodeActor::BeginPlay()
{
	Super::BeginPlay();
}

void AMetropiaBattleBoardMapNodeActor::SetPlatformActor(AMetropiaBattleBoardPlatformActor* actor)
{
	platformActor = actor;
}

AMetropiaBattleBoardPlatformActor* AMetropiaBattleBoardMapNodeActor::GetPlatformActor()
{
	return platformActor;
}

/**
 * @brief 이 엑터를 클릭할 때 실행할 함수
 * @author 이성호
 * @details 클릭 시 timer을 생성하여 잠시 머터리얼을 변경하고 되돌린다.
 */
void AMetropiaBattleBoardMapNodeActor::OnClick()
{
	if (IsExecuting)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaBattleBoardMapNodeActor::OnClick IsExecuting is true"));
		return;
	}

	if (!clickedMaterial)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapNodeActor::OnClick clickedMaterial is nullptr"));
		return;
	}

	if (clickedMaterialDuration <= 0.f)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapNodeActor::OnClick clickedMaterialDuration must be greater than 0"));
		return;
	}

	highlightMesh->SetOverlayMaterial(clickedMaterial);

	IsExecuting = true;

	GetWorldTimerManager().SetTimer(
		OnClickTimerHandle,
		this,
		&AMetropiaBattleBoardMapNodeActor::ClickEvent,
		clickedMaterialDuration,
		false
	);
}

void AMetropiaBattleBoardMapNodeActor::OnHover()
{
	UE_LOG(LogTemp, Display, TEXT("AMetropiaBattleBoardMapNodeActor::OnHover : %s hovered !!!!"), *GetName());
}

void AMetropiaBattleBoardMapNodeActor::OnActiveEscape()
{
	SetNodeMaterial(escapeMaterial);
}

void AMetropiaBattleBoardMapNodeActor::OnActiveLock()
{
	SetNodeMaterial(lockMaterial);
}

void AMetropiaBattleBoardMapNodeActor::OnActiveHunting()
{
	SetNodeMaterial(huntingMaterial);
}

void AMetropiaBattleBoardMapNodeActor::OnActiveMedical()
{
	SetNodeMaterial(medicalMaterial);
}

void AMetropiaBattleBoardMapNodeActor::ResetMaterial()
{
	SetNodeMaterial(defaultMaterial);
}

void AMetropiaBattleBoardMapNodeActor::SetMapNameText(FText text)
{
	SetText_BattleBoardActorWidget(text);
}

void AMetropiaBattleBoardMapNodeActor::SetNodeMaterial(UMaterialInterface* materialPtr) const
{
	UMeshComponent* MeshComponent = FindComponentByClass<UMeshComponent>();
	if (!MeshComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("AMetropiaBattleBoardMapNodeActor::OnActiveEscape MeshComponent is nullptr"));
		return;
	}

	if (!materialPtr)
	{
		return;
	}
		
	MeshComponent->SetMaterial(0,materialPtr);		
}

void AMetropiaBattleBoardMapNodeActor::ClickEvent()
{
	if (highlightMesh)
	{
		highlightMesh->SetOverlayMaterial(nullptr);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("AMetropiaBattleBoardMapNodeActor::ClickEvent MeshComponent is nullptr"));
	}

	IsExecuting = false;
	GetWorldTimerManager().ClearTimer(OnClickTimerHandle);
}

UBattleBoardActorWidget* AMetropiaBattleBoardMapNodeActor::GetBattleBoardActorWidget()
{
	if (!IsValid(BattleBoardActorWidget))
	{
		return nullptr;
	}

	if (!IsValid(BattleBoardActorWidget->GetWidget()))
	{
		BattleBoardActorWidget->InitWidget();
	}
	
	UBattleBoardActorWidget* Widget = Cast<UBattleBoardActorWidget>(BattleBoardActorWidget->GetWidget());
	if (!IsValid(Widget))
	{
		return nullptr;
	}
	
	return Widget;
}

void AMetropiaBattleBoardMapNodeActor::SetText_BattleBoardActorWidget(const FText& Text)
{
	UBattleBoardActorWidget* Widget = GetBattleBoardActorWidget();
	if (!IsValid(Widget))
	{
		return;
	}
	
	if (Widget->TextBlock_NodeName)
	{
		Widget->TextBlock_NodeName->SetText(Text);
	}
}

