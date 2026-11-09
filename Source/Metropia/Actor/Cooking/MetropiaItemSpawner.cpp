/*
* [261105] 후처리 포커스 외곽선을 레벨 시작 때 카메라에 미리 붙임(KAN-1131)
* @date 2026-11-05
*/
/*
* [261027] 포커스 안내 숨김 전에 애니메이션 정지 및 상태 복원
* @date 2026-10-27
*/
/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 중복 include 정리
*/
// @date 2026-10-23
/*
* [261020] 상호작용 가능할 때(포커스) 스포너 위에 키·문장 안내 위젯 표시
* [261020] 상호작용을 받을 때 안내 위젯의 점멸 애니메이션을 한 번 재생
* @date 2026-10-20
*/

#include "MetropiaItemSpawner.h"
#include "MetropiaCookingCameraPostProcess.h"
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"

#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/CollisionChannels.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionActionWidget.h"
#include "Metropia/UI/Cooking/WorldIconWidget.h"

AMetropiaItemSpawner::AMetropiaItemSpawner()
{
	QuestInteractionComponent = CreateDefaultSubobject<UQuestInteractionComponent>(TEXT("QuestInteractionComponent"));

	PrimaryActorTick.bCanEverTick = false;
	
	bReplicates = true;

	SpawnerMesh = CreateDefaultSubobject<UStaticMeshComponent>("SpawnerMesh");
	SetRootComponent(SpawnerMesh);
	SpawnerMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SpawnerMesh->SetCollisionObjectType(ECC_WorldStatic);
	SpawnerMesh->SetCollisionResponseToAllChannels(ECR_Block);

	// F키 상호작용이 이 액터를 찾는 유일한 조건이다.
	// 위의 전 채널 설정에 이미 포함되지만, 의도가 남도록 명시한다.
	SpawnerMesh->SetCollisionResponseToChannel(ECC_ItemTrace, ECR_Block);

	// 스폰할 아이템이 무엇인지 보여주는 아이콘.
	// 콜리전을 끄지 않으면 F키 오버랩 후보에 위젯 컴포넌트까지 걸릴 수 있다.
	ItemIconWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("ItemIconWidget"));
	ItemIconWidget->SetupAttachment(SpawnerMesh);
	ItemIconWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 상호작용 가능할 때만 보이는 안내. 위와 같은 이유로 콜리전을 끈다.
	PromptWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("PromptWidget"));
	PromptWidget->SetupAttachment(SpawnerMesh);
	PromptWidget->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));
	PromptWidget->SetWidgetSpace(EWidgetSpace::Screen);
	PromptWidget->SetDrawAtDesiredSize(true);
	PromptWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PromptWidget->SetVisibility(false);
}

void AMetropiaItemSpawner::BeginPlay()
{
	Super::BeginPlay();

	// 아이콘은 로컬 시각 요소다. HasAuthority()로 가드하면 클라이언트에서 빈 아이콘이 남는다.
	RefreshItemIcon();
	ApplyPromptContent();

	// 포커스 외곽선이 후처리 머티리얼이면 레벨 시작 때 카메라에 미리 붙인다(재료 스포너). ( 261105 : KAN-1131 )
	MetropiaCookingCameraPostProcess::WarmUp(this, FocusOverlayMaterial);
}

void AMetropiaItemSpawner::ApplyPromptContent()
{
	// 데디케이트 서버에는 위젯이 없다. WidgetClass를 지정하지 않은 BP는 안내를 쓰지 않는 것이다.
	if (IsNetMode(NM_DedicatedServer) || !IsValid(PromptWidget) || !PromptWidget->GetWidgetClass())
	{
		return;
	}

	// UWidgetComponent가 아직 유저 위젯을 만들지 않았을 수 있으므로 한 번 더 시도한다.
	UMetropiaInteractionActionWidget* ActionWidget = Cast<UMetropiaInteractionActionWidget>(PromptWidget->GetUserWidgetObject());
	if (!ActionWidget)
	{
		PromptWidget->InitWidget();
		ActionWidget = Cast<UMetropiaInteractionActionWidget>(PromptWidget->GetUserWidgetObject());
	}

	if (!ActionWidget)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaItemSpawner::ApplyPromptContent could not resolve a UMetropiaInteractionActionWidget. "
				"Set PromptWidget's WidgetClass to a UMetropiaInteractionActionWidget based WBP. Actor=%s"),
			*GetNameSafe(this));
		return;
	}

	ActionWidget->SetInteractionAction(PromptInputAction, PromptText);
}

bool AMetropiaItemSpawner::RefreshItemIcon()
{
	if (!IsValid(ItemIconWidget))
	{
		return false;
	}

	UTexture2D* Icon = UMetropiaBlueprintFunctionLibrary::FindCatalogIconFromActorClass(ItemActorClass);
	if (!Icon)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaItemSpawner::RefreshItemIcon found no icon fragment. Class=%s Actor=%s"),
			*GetNameSafe(ItemActorClass),
			*GetNameSafe(this));
		return false;
	}

	// UWidgetComponent가 아직 유저 위젯을 만들지 않았을 수 있으므로 한 번 더 시도한다.
	// 아이콘은 한 번만 설정하면 되는 값이라, 여기서 포기하면 영구히 빈 아이콘으로 남는다.
	UUserWidget* UserWidget = ItemIconWidget->GetUserWidgetObject();
	if (!UserWidget)
	{
		ItemIconWidget->InitWidget();
		UserWidget = ItemIconWidget->GetUserWidgetObject();
	}

	UWorldIconWidget* IconWidget = Cast<UWorldIconWidget>(UserWidget);
	if (!IconWidget)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaItemSpawner::RefreshItemIcon could not resolve a UWorldIconWidget. "
				"Set the widget component's WidgetClass to a UWorldIconWidget based WBP. Actor=%s"),
			*GetNameSafe(this));
		return false;
	}

	IconWidget->SetIcon(Icon);
	return true;
}

void AMetropiaItemSpawner::MulticastPlayPromptFlash_Implementation()
{
	// 포커스되지 않아 숨겨진 위젯에서 재생하면 애니메이션이 중간에 멈춰 다음에 이어 재생되므로 보일 때만 재생한다.
	if (!IsValid(PromptWidget) || !PromptWidget->IsVisible())
	{
		return;
	}

	if (UMetropiaInteractionActionWidget* ActionWidget = Cast<UMetropiaInteractionActionWidget>(PromptWidget->GetUserWidgetObject()))
	{
		ActionWidget->PlayFlash();
	}
}

bool AMetropiaItemSpawner::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!HasAuthority() || !IsValid(Interactor) || !ItemActorClass)
	{
		return false;
	}

	// 아이템을 담을 수 있는지와 상관없이 상호작용을 받은 순간을 안내 위젯에 알린다.
	MulticastPlayPromptFlash();

	UMeropiaCookingHeldItemComponent* HeldItemComponent = Interactor->FindComponentByClass<UMeropiaCookingHeldItemComponent>();

	if (!IsValid(HeldItemComponent))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaItemSpawner::TryWorldInteract: "
				 "Interactor has no HeldItemComponent. Interactor=%s"),
				 *GetNameSafe(Interactor));
		return false;
	}

	return HeldItemComponent->TryAcquireItem(ItemActorClass);
}

void AMetropiaItemSpawner::SetInteractionFocused_Implementation(AActor* Interactor, bool bFocused)
{
	// 포커스는 로컬 플레이어에게만 호출되므로 안내도 그 플레이어 화면에만 보인다.
	if (IsValid(PromptWidget))
	{
		UMetropiaInteractionActionWidget::SetComponentVisibility(PromptWidget, bFocused);
	}

	if (!IsValid(SpawnerMesh))
	{
		return;
	}
	
	if (bFocused)
	{
		SpawnerMesh->SetOverlayMaterial(FocusOverlayMaterial);		
	}
	else
	{
		SpawnerMesh->SetOverlayMaterial(nullptr);		
	}
}
