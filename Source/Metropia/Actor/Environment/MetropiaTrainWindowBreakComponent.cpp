/*
* [261105] 도착 후 열차 유리와 창문 판을 모두 끄는 HideAllGlass 추가 (KAN-1134)
* [261106] 창문이 깨질 때 SFX 재생 추가 (연속 재생은 MinBreakSoundInterval로 제한)
* @date 2026-11-06
*/
#include "MetropiaTrainWindowBreakComponent.h"

#include "MetropiaTrainWindow.h"
#include "Metropia/GameInstance/MetropiaSoundFunctionLibrary.h"
#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "TimerManager.h"

namespace
{
	// 사운드 데이터 에셋(DA_MetropiaAudio)에 등록하는 id와 반드시 같아야 한다.
	const FName WindowBreakSoundId(TEXT("SFX_Train_WindowBreak"));
}

UMetropiaTrainWindowBreakComponent::UMetropiaTrainWindowBreakComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// 기본값: 열차 메시의 창 유리 머티리얼과 투명 대체 머티리얼. BP_Train에서 바꿀 수 있다.
	GlassMaterialsToHide.Add(TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Visual/Glass/MI_TrainGlass_Window.MI_TrainGlass_Window"))));
	HiddenMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Visual/Glass/M_TrainGlass_Hidden.M_TrainGlass_Hidden")));
}

void UMetropiaTrainWindowBreakComponent::BeginPlay()
{
	Super::BeginPlay();
	RefreshWindows();
}

void UMetropiaTrainWindowBreakComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StaggerTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void UMetropiaTrainWindowBreakComponent::CollectWindows()
{
	Windows.Reset();

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	TArray<AActor*> Candidates;
	Owner->GetAllChildActors(Candidates, /*bIncludeDescendants*/ true);
	Owner->GetAttachedActors(Candidates, /*bResetArray*/ false, /*bRecursivelyIncludeAttachedActors*/ true);

	for (AActor* Candidate : Candidates)
	{
		if (AMetropiaTrainWindow* Window = Cast<AMetropiaTrainWindow>(Candidate))
		{
			Windows.AddUnique(Window);
		}
	}
}

void UMetropiaTrainWindowBreakComponent::RefreshWindows()
{
	CollectWindows();

	// 온전한 판은 BreakWindows 전까지 숨겨 둔다 (열차 메시에 이미 유리가 있으므로)
	for (const TWeakObjectPtr<AMetropiaTrainWindow>& Window : Windows)
	{
		if (AMetropiaTrainWindow* W = Window.Get())
		{
			W->bStartWithPaneHidden = true;
			W->SetIntactPaneVisible(false);
		}
	}

	if (Windows.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("MetropiaTrainWindowBreakComponent(%s): no AMetropiaTrainWindow found. Place window actors as child actors of the train."), *GetNameSafe(GetOwner()));
	}
}

bool UMetropiaTrainWindowBreakComponent::IsHiddenTarget(const UMaterialInterface* Material, const TArray<const UMaterialInterface*>& Targets) const
{
	// 머티리얼 인스턴스의 부모를 따라 올라가며 대상 목록과 비교한다
	while (Material)
	{
		if (Targets.Contains(Material))
		{
			return true;
		}
		const UMaterialInstance* Instance = Cast<UMaterialInstance>(Material);
		Material = Instance ? Instance->Parent.Get() : nullptr;
	}
	return false;
}

void UMetropiaTrainWindowBreakComponent::HideTrainGlass()
{
	AActor* Owner = GetOwner();
	UMaterialInterface* Hidden = HiddenMaterial.LoadSynchronous();
	if (!Owner || !Hidden)
	{
		UE_LOG(LogTemp, Warning, TEXT("MetropiaTrainWindowBreakComponent(%s): HiddenMaterial is not set. The train glass will stay visible."), *GetNameSafe(Owner));
		return;
	}

	TArray<const UMaterialInterface*> Targets;
	for (const TSoftObjectPtr<UMaterialInterface>& Soft : GlassMaterialsToHide)
	{
		if (const UMaterialInterface* Mat = Soft.LoadSynchronous())
		{
			Targets.Add(Mat);
		}
	}
	if (Targets.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("MetropiaTrainWindowBreakComponent(%s): GlassMaterialsToHide is empty or failed to load."), *GetNameSafe(Owner));
		return;
	}

	// 소유 액터와 그 자식 액터의 모든 메시. 단, 창문 액터 자신의 판/파편은 제외한다.
	TArray<AActor*> Actors;
	Actors.Add(Owner);
	Owner->GetAllChildActors(Actors, true);

	int32 HiddenCount = 0;
	for (AActor* Actor : Actors)
	{
		if (!IsValid(Actor) || Actor->IsA<AMetropiaTrainWindow>())
		{
			continue;
		}

		TArray<UMeshComponent*> Meshes;
		Actor->GetComponents<UMeshComponent>(Meshes);
		for (UMeshComponent* Mesh : Meshes)
		{
			const int32 NumSlots = Mesh->GetNumMaterials();
			for (int32 Slot = 0; Slot < NumSlots; ++Slot)
			{
				const UMaterialInterface* Current = Mesh->GetMaterial(Slot);
				if (Current && IsHiddenTarget(Current, Targets))
				{
					Mesh->SetMaterial(Slot, Hidden);
					++HiddenCount;
				}
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("MetropiaTrainWindowBreakComponent(%s): hid %d glass slot(s)"), *GetNameSafe(Owner), HiddenCount);
}

void UMetropiaTrainWindowBreakComponent::HideAllGlass()
{
	HideTrainGlass();

	// 온전한 판도 숨긴다. 이미 깨진 창은 SetIntactPaneVisible이 무시한다.
	for (const TWeakObjectPtr<AMetropiaTrainWindow>& Window : Windows)
	{
		if (AMetropiaTrainWindow* W = Window.Get())
		{
			W->SetIntactPaneVisible(false);
		}
	}
}

void UMetropiaTrainWindowBreakComponent::PrepareGlass()
{
	if (bGlassPrepared)
	{
		return;
	}
	bGlassPrepared = true;

	// 1) 열차 유리를 투명으로 + 같은 프레임에 창문 액터의 온전한 판을 보이게 한다 (같은 머티리얼이라 티가 나지 않는다)
	HideTrainGlass();
	for (const TWeakObjectPtr<AMetropiaTrainWindow>& Window : Windows)
	{
		if (AMetropiaTrainWindow* W = Window.Get())
		{
			W->SetIntactPaneVisible(true);
		}
	}
}

void UMetropiaTrainWindowBreakComponent::BreakWindowAt(AMetropiaTrainWindow* Window, const FVector& WorldImpactPoint, const FVector& WorldImpactDir, float Strength)
{
	if (!IsValid(Window) || Window->IsBroken())
	{
		return;
	}

	PrepareGlass();
	if (PieceCountOverride > 0)
	{
		Window->TargetPieceCount = PieceCountOverride;
	}
	Window->BreakGlass(WorldImpactPoint, WorldImpactDir, Strength);
	PlayBreakSound();
}

void UMetropiaTrainWindowBreakComponent::BreakWindow(AMetropiaTrainWindow* Window)
{
	if (!IsValid(Window) || Window->IsBroken())
	{
		return;
	}

	// 몬스터가 바깥에서 부딪히는 상황: 창 중심 근처 임의 지점, 안쪽(-X)으로 약간 흔들린 방향
	const FTransform WindowXf = Window->GetActorTransform();
	FRandomStream Rand(Window->GetUniqueID() + FMath::RandRange(0, 100000));
	const FVector LocalPoint(0.0, Rand.FRandRange(-ImpactScatter.X, ImpactScatter.X), Rand.FRandRange(-ImpactScatter.Y, ImpactScatter.Y));
	const FVector LocalDir = FVector(-1.0, Rand.FRandRange(-0.25f, 0.25f), Rand.FRandRange(-0.25f, 0.1f)).GetSafeNormal();

	if (PieceCountOverride > 0)
	{
		Window->TargetPieceCount = PieceCountOverride;
	}
	Window->BreakGlass(WindowXf.TransformPosition(LocalPoint), WindowXf.TransformVectorNoScale(LocalDir), ImpactStrength);
	PlayBreakSound();
}

void UMetropiaTrainWindowBreakComponent::PlayBreakSound()
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 연달아 깨지는 창문마다 재생하면 소리가 겹치므로 마지막 재생 후 최소 간격 안에서는 건너뛴다.
	const double Now = World->GetTimeSeconds();
	if (Now - LastBreakSoundTime < MinBreakSoundInterval)
	{
		return;
	}
	LastBreakSoundTime = Now;

	// PlaySFX는 위치를 쓰지 않는 2D 재생이다.
	UMetropiaSoundFunctionLibrary::PlaySFX(this, WindowBreakSoundId, FVector::ZeroVector);
}

void UMetropiaTrainWindowBreakComponent::BreakWindows(const FVector& SpawnLocation, int32 MaxWindows)
{
	if (bBreakStarted)
	{
		return;
	}
	bBreakStarted = true;

	PrepareGlass();

	// 몬스터 위치에서 가까운 창문부터
	TArray<TWeakObjectPtr<AMetropiaTrainWindow>> Sorted = Windows;
	Sorted.RemoveAll([](const TWeakObjectPtr<AMetropiaTrainWindow>& W) { return !W.IsValid() || W->IsBroken(); });
	Sorted.Sort([&SpawnLocation](const TWeakObjectPtr<AMetropiaTrainWindow>& A, const TWeakObjectPtr<AMetropiaTrainWindow>& B)
	{
		return FVector::DistSquared(A->GetActorLocation(), SpawnLocation) < FVector::DistSquared(B->GetActorLocation(), SpawnLocation);
	});
	if (MaxWindows > 0 && Sorted.Num() > MaxWindows)
	{
		Sorted.SetNum(MaxWindows);
	}

	PendingBreaks = MoveTemp(Sorted);
	NextPendingIndex = 0;

	if (BreakStagger <= 0.0f)
	{
		while (NextPendingIndex < PendingBreaks.Num())
		{
			BreakNextPending();
		}
		return;
	}

	// 첫 창은 즉시, 나머지는 BreakStagger 간격으로
	BreakNextPending();
	if (NextPendingIndex < PendingBreaks.Num())
	{
		GetWorld()->GetTimerManager().SetTimer(StaggerTimer, this, &UMetropiaTrainWindowBreakComponent::BreakNextPending, BreakStagger, true);
	}
}

void UMetropiaTrainWindowBreakComponent::BreakNextPending()
{
	if (PendingBreaks.IsValidIndex(NextPendingIndex))
	{
		BreakWindow(PendingBreaks[NextPendingIndex].Get());
		++NextPendingIndex;
	}

	if (NextPendingIndex >= PendingBreaks.Num())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(StaggerTimer);
		}
	}
}

void UMetropiaTrainWindowBreakComponent::ClearPieces()
{
	for (const TWeakObjectPtr<AMetropiaTrainWindow>& Window : Windows)
	{
		if (AMetropiaTrainWindow* W = Window.Get())
		{
			W->ClearPiecesImmediately();
		}
	}
}
