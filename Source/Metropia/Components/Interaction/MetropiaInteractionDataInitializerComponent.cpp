/*
* [261006] 아이콘 컴포넌트가 없는 DT 등록 액터에 InteractionIconComponent 런타임 추가
* [261006] DT 등록 클래스의 기존 데이터 갱신과 런타임 컴포넌트 생성 구현
* [261006] 아이콘 컴포넌트의 로컬 오프셋을 DT 값으로 적용
* [261006] 로컬 오프셋을 기준점 오프셋(SetAnchorOffset)으로 변경
* @date 2026-10-06
*/

#include "MetropiaInteractionDataInitializerComponent.h"

#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "MetropiaInteractionDataComponent.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionIconComponent.h"
#include "Metropia/Interface/MetropiaWorldInteractableInterface.h"

UMetropiaInteractionDataInitializerComponent::UMetropiaInteractionDataInitializerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	InteractionDataTable = TSoftObjectPtr<UDataTable>(FSoftObjectPath(
		TEXT("/Game/Blueprints/UI/Common/Interaction/DT_InteractionData.DT_InteractionData")));
}

bool UMetropiaInteractionDataInitializerComponent::InitializeInteractions()
{
	UWorld* World = GetWorld();
	const AGameModeBase* GameMode = Cast<AGameModeBase>(GetOwner());
	if (!IsValid(World) || !World->IsGameWorld() || !IsValid(GameMode) || !GameMode->HasAuthority())
	{
		return false;
	}

	StopWatchingActors();
	CachedInteractionRows.Reset();
	UDataTable* Table = InteractionDataTable.LoadSynchronous();
	if (!IsValid(Table) || Table->GetRowStruct() != FMetropiaInteractionDataTableRow::StaticStruct())
	{
		UE_LOG(LogTemp, Warning, TEXT("[%s] 상호작용 DT 또는 행 구조체가 올바르지 않습니다: %s"),
			*GetNameSafe(GetOwner()), *InteractionDataTable.ToString());
		return false;
	}

	TArray<FName> RowNames = Table->GetRowNames();
	RowNames.Sort(FNameLexicalLess());
	for (const FName RowName : RowNames)
	{
		const FMetropiaInteractionDataTableRow* Row = Table->FindRow<FMetropiaInteractionDataTableRow>(
			RowName, TEXT("InitializeInteractions"), false);
		UClass* ActorClass = Row ? Row->ActorClass.LoadSynchronous() : nullptr;
		if (!IsValid(ActorClass) || !ActorClass->IsChildOf(AActor::StaticClass()) ||
			!ActorClass->ImplementsInterface(UMetropiaWorldInteractableInterface::StaticClass()))
		{
			UE_LOG(LogTemp, Warning, TEXT("[%s] 상호작용 DT의 대상 클래스가 올바르지 않습니다: %s"),
				*GetNameSafe(Table), *RowName.ToString());
			continue;
		}
		if (CachedInteractionRows.Contains(ActorClass))
		{
			UE_LOG(LogTemp, Warning, TEXT("[%s] 상호작용 DT의 중복 클래스 행을 건너뜁니다: %s"),
				*GetNameSafe(Table), *RowName.ToString());
			continue;
		}
		CachedInteractionRows.Add(ActorClass, *Row);
	}

	ActorSpawnedHandle = World->AddOnActorSpawnedHandler(
		FOnActorSpawned::FDelegate::CreateUObject(this, &ThisClass::HandleActorSpawned));
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		ApplyInteractionData(*It);
	}
	return true;
}

bool UMetropiaInteractionDataInitializerComponent::ApplyInteractionData(AActor* TargetActor)
{
	if (!IsValid(TargetActor) || TargetActor->GetWorld() != GetWorld() ||
		!TargetActor->Implements<UMetropiaWorldInteractableInterface>())
	{
		return false;
	}
	const FMetropiaInteractionDataTableRow* Row = CachedInteractionRows.Find(TargetActor->GetClass());
	if (!Row)
	{
		return false;
	}

	UMetropiaInteractionDataComponent* DataComponent =
		TargetActor->FindComponentByClass<UMetropiaInteractionDataComponent>();
	const bool bNeedsComponent = !IsValid(DataComponent);
	if (bNeedsComponent)
	{
		DataComponent = NewObject<UMetropiaInteractionDataComponent>(TargetActor, NAME_None, RF_Transient);
		TargetActor->AddInstanceComponent(DataComponent);
	}
	DataComponent->SetInteractionData(Row->TargetDisplayName, Row->InteractionActionTexts);
	if (bNeedsComponent)
	{
		DataComponent->RegisterComponent();
	}

	// 아이콘 컴포넌트가 없는 액터에만 추가한다. 이미 있으면 액터가 직접 가용 상태를 관리하므로 건드리지 않는다.
	UMetropiaInteractionIconComponent* IconComponent =
		TargetActor->FindComponentByClass<UMetropiaInteractionIconComponent>();
	if (!IsValid(IconComponent))
	{
		IconComponent = NewObject<UMetropiaInteractionIconComponent>(TargetActor, NAME_None, RF_Transient);
		TargetActor->AddInstanceComponent(IconComponent);
		IconComponent->RegisterComponent();
		// 아이콘 컴포넌트가 있는데 가용 상태가 꺼져 있으면 상호작용 대상 선택에서 제외되므로 켜둔다.
		IconComponent->SetInteractionAvailable(true);
	}
	// 가용 상태와 달리 기준점 위치는 DT가 정하므로 새로 만든 컴포넌트와 기존 컴포넌트 모두에 적용한다.
	IconComponent->SetAnchorOffset(Row->InteractionAnchorOffset);
	return true;
}

void UMetropiaInteractionDataInitializerComponent::HandleActorSpawned(AActor* SpawnedActor)
{
	ApplyInteractionData(SpawnedActor);
}

void UMetropiaInteractionDataInitializerComponent::StopWatchingActors()
{
	if (ActorSpawnedHandle.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			World->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
		}
		ActorSpawnedHandle.Reset();
	}
}

void UMetropiaInteractionDataInitializerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopWatchingActors();
	CachedInteractionRows.Reset();
	Super::EndPlay(EndPlayReason);
}
