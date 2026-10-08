#include "MetropiaItemSpawner.h"

#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/CollisionChannels.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Cooking/WorldIconWidget.h"

AMetropiaItemSpawner::AMetropiaItemSpawner()
{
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
}

void AMetropiaItemSpawner::BeginPlay()
{
	Super::BeginPlay();

	// 아이콘은 로컬 시각 요소다. HasAuthority()로 가드하면 클라이언트에서 빈 아이콘이 남는다.
	RefreshItemIcon();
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

bool AMetropiaItemSpawner::TryWorldInteract_Implementation(AActor* Interactor)
{
	if (!HasAuthority())
	{
		return false;
	}

	if (!ItemActorClass)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaItemSpawner::TryWorldInteract ItemActorClass is not set. Actor=%s"),
			*GetNameSafe(this));
		return false;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaItemSpawner::TryWorldInteract has no valid world. Actor=%s"),
			*GetNameSafe(this));
		return false;
	}

	FTransform SpawnTransform = GetActorTransform();
	if (IsValid(SpawnPoint))
	{
		SpawnTransform = SpawnPoint->GetActorTransform();
	}
	else
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaItemSpawner::TryWorldInteract SpawnPoint is not set. Using spawner transform. Actor=%s"),
			*GetNameSafe(this));
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AMeropiaCookingItemActor* SpawnedItem = World->SpawnActor<AMeropiaCookingItemActor>(
		ItemActorClass,
		SpawnTransform,
		SpawnParameters);

	if (!IsValid(SpawnedItem))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMetropiaItemSpawner::TryWorldInteract failed to spawn. Class=%s Actor=%s"),
			*GetNameSafe(ItemActorClass),
			*GetNameSafe(this));
		return false;
	}
	
	return true;
}
