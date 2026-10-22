#include "MetropiaNiagaraStressTestActor.h"

#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MetropiaNiagaraDataAsset.h"
#include "MetropiaNiagaraSettings.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/UObjectIterator.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "Metropia/Niagara/MetropiaNiagaraSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogMetropiaNiagaraStress, Log, All);

namespace
{
	// 한 프레임에 몰아서 스폰하는 상한. 프레임이 튀어도 스폰이 폭주하지 않게 한다.
	constexpr int32 MaxSpawnsPerTick = 64;
	// Stop 후 GC가 실제로 돈 뒤 최종 수치를 찍을 때까지 기다리는 시간(초)
	constexpr double SettleSeconds = 1.5;
	constexpr int32 OnScreenKey = 0x4E53;

	static FAutoConsoleCommandWithWorldAndArgs GMetropiaNiagaraStressCommand(
		TEXT("Metropia.NiagaraStress"),
		TEXT("나이아가라 스트레스 테스트 제어. 인자: start | stop | reset | gc | status | ")
		TEXT("path <subsystem|pooled> | attach <at|attached|both> | rate <초당 개수> | ")
		TEXT("destroyloops <0|1> | gcinterval <초> | lifetime <초>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			AMetropiaNiagaraStressTestActor* Actor = AMetropiaNiagaraStressTestActor::FindInWorld(World);
			if (!IsValid(Actor))
			{
				UE_LOG(LogMetropiaNiagaraStress, Warning, TEXT("월드에 AMetropiaNiagaraStressTestActor가 없습니다. L_NiagaraStressTest 레벨에서 실행하세요."));
				return;
			}
			if (!Actor->ApplyConsoleCommand(Args))
			{
				UE_LOG(LogMetropiaNiagaraStress, Warning, TEXT("알 수 없는 인자입니다. `Metropia.NiagaraStress ?` 로 사용법을 보세요."));
			}
		}));
}

AMetropiaNiagaraStressTestActor::AMetropiaNiagaraStressTestActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mover = CreateDefaultSubobject<USceneComponent>(TEXT("Mover"));
	Mover->SetupAttachment(Root);
}

AMetropiaNiagaraStressTestActor* AMetropiaNiagaraStressTestActor::FindInWorld(const UWorld* World)
{
	if (!IsValid(World))
	{
		return nullptr;
	}

	for (TActorIterator<AMetropiaNiagaraStressTestActor> It(const_cast<UWorld*>(World)); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void AMetropiaNiagaraStressTestActor::BeginPlay()
{
	Super::BeginPlay();

	ResetBaseline();
	if (bAutoStart)
	{
		StartStress();
	}
}

void AMetropiaNiagaraStressTestActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Tracked.Empty();
	Super::EndPlay(EndPlayReason);
}

void AMetropiaNiagaraStressTestActor::RebuildTagList()
{
	TagList.Reset();

	for (const FGameplayTag& Tag : TagsOverride)
	{
		if (Tag.IsValid())
		{
			TagList.Add(Tag);
		}
	}
	if (TagList.Num() > 0)
	{
		return;
	}

	const UMetropiaNiagaraSettings* Settings = GetDefault<UMetropiaNiagaraSettings>();
	const UMetropiaNiagaraDataAsset* DataAsset = IsValid(Settings) ? Settings->DefaultNiagaraDataAsset.LoadSynchronous() : nullptr;
	if (!IsValid(DataAsset))
	{
		return;
	}

	for (const FMetropiaNiagaraEntry& Entry : DataAsset->NiagaraEntries)
	{
		if (Entry.NiagaraTag.IsValid() && IsValid(Entry.NiagaraSystem))
		{
			TagList.AddUnique(Entry.NiagaraTag);
		}
	}
}

void AMetropiaNiagaraStressTestActor::StartStress()
{
	if (State == EState::Running)
	{
		return;
	}

	RebuildTagList();
	if (TagList.IsEmpty())
	{
		UE_LOG(LogMetropiaNiagaraStress, Error, TEXT("스폰할 태그가 없습니다. ProjectSettings의 DefaultNiagaraDataAsset(DA_MeropiaNiagara)과 TagsOverride를 확인하세요."));
		return;
	}

	const double Now = FPlatformTime::Seconds();
	State = EState::Running;
	RunStartTime = Now;
	LastReportTime = Now;
	LastGCTime = Now;
	SpawnAccumulator = 0.f;
	NextTagIndex = 0;
	OpenCsv();

	FString TagNames;
	for (const FGameplayTag& Tag : TagList)
	{
		TagNames += Tag.ToString() + TEXT(" ");
	}
	UE_LOG(LogMetropiaNiagaraStress, Display,
		TEXT("START rate=%.1f/s path=%s attach=%s loopLifetime=%.1fs destroyLoops=%d forceGC=%.1fs duration=%.1fs tags(%d)=%s"),
		SpawnsPerSecond, *UEnum::GetValueAsString(SpawnPath), *UEnum::GetValueAsString(AttachMode), LoopLifetime,
		bDestroyLoopComponents ? 1 : 0, ForceGCInterval, DurationSeconds, TagList.Num(), *TagNames);
}

void AMetropiaNiagaraStressTestActor::StopStress()
{
	if (State != EState::Running)
	{
		return;
	}

	FinishLoops();
	State = EState::Draining;
	DrainStartTime = FPlatformTime::Seconds();
	UE_LOG(LogMetropiaNiagaraStress, Display, TEXT("STOP 스폰 중단. %.1f초 뒤 GC를 돌려 최종 수치를 기록합니다."), DrainSeconds);
}

void AMetropiaNiagaraStressTestActor::ResetBaseline()
{
	TotalSpawned = 0;
	TotalFailed = 0;
	TotalManualStopped = 0;
	BaselineMemMB = GetUsedPhysicalMB();
	PeakMemMB = BaselineMemMB;
	MemAtLastReport = BaselineMemMB;

	int32 Valid = 0;
	CountNiagaraObjects(Valid, BaselineNiagaraTotal);
}

void AMetropiaNiagaraStressTestActor::ForceGC()
{
	if (GEngine)
	{
		GEngine->ForceGarbageCollection(true);
		LastGCTime = FPlatformTime::Seconds();
		UE_LOG(LogMetropiaNiagaraStress, Display, TEXT("GC 요청"));
	}
}

double AMetropiaNiagaraStressTestActor::GetUsedPhysicalMB() const
{
	return static_cast<double>(FPlatformMemory::GetStats().UsedPhysical) / (1024.0 * 1024.0);
}

void AMetropiaNiagaraStressTestActor::CountNiagaraObjects(int32& OutValid, int32& OutTotal) const
{
	OutValid = 0;
	OutTotal = 0;

	const UWorld* World = GetWorld();
	for (TObjectIterator<UNiagaraComponent> It(RF_ClassDefaultObject | RF_ArchetypeObject); It; ++It)
	{
		if (It->GetWorld() != World)
		{
			continue;
		}
		++OutTotal;
		if (IsValid(*It))
		{
			++OutValid;
		}
	}
}

void AMetropiaNiagaraStressTestActor::SpawnOne()
{
	UMetropiaNiagaraSubsystem* Subsystem = UMetropiaNiagaraFunctionLibrary::GetMetropiaNiagaraSubsystem(this);
	const FGameplayTag Tag = TagList[NextTagIndex % TagList.Num()];
	++NextTagIndex;
	++SpawnSerial;

	FMetropiaNiagaraEntry Entry;
	if (!IsValid(Subsystem) || !Subsystem->GetNiagaraEntry(Tag, Entry))
	{
		++TotalFailed;
		return;
	}

	const bool bAttached = AttachMode == EMetropiaNiagaraStressAttach::Attached
		|| (AttachMode == EMetropiaNiagaraStressAttach::Both && (SpawnSerial % 2) == 0);

	const FVector2D Offset2D = FMath::RandPointInCircle(SpawnRadius);
	const FVector Offset(Offset2D.X, Offset2D.Y, 0.f);
	const FRotator Rotation = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f);

	UNiagaraComponent* Spawned = nullptr;
	if (SpawnPath == EMetropiaNiagaraStressPath::Subsystem)
	{
		Spawned = bAttached
			? UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAttached(this, Tag, Mover, NAME_None, FVector::ZeroVector, Rotation)
			: UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(this, Tag, GetActorLocation() + Offset, Rotation);
	}
	else
	{
		Spawned = bAttached
			? UNiagaraFunctionLibrary::SpawnSystemAttached(
				Entry.NiagaraSystem, Mover, NAME_None, FVector::ZeroVector, Rotation, Entry.Scale,
				EAttachLocation::KeepRelativeOffset, Entry.bAutoDestroy, ENCPoolMethod::AutoRelease, Entry.bAutoActivate)
			: UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				GetWorld(), Entry.NiagaraSystem, GetActorLocation() + Offset, Rotation, Entry.Scale,
				Entry.bAutoDestroy, Entry.bAutoActivate, ENCPoolMethod::AutoRelease);
	}

	if (!IsValid(Spawned))
	{
		++TotalFailed;
		return;
	}

	++TotalSpawned;

	FTrackedComponent Item;
	Item.Component = Spawned;
	Item.SpawnTime = FPlatformTime::Seconds();
	// bAutoDestroy가 꺼진 시스템은 게임 코드가 직접 끄는 루프 이펙트다. 여기서도 같은 방식으로 끈다.
	Item.bNeedsManualStop = !Entry.bAutoDestroy;
	Tracked.Add(Item);
}

void AMetropiaNiagaraStressTestActor::TickTracked(double Now)
{
	for (int32 Index = Tracked.Num() - 1; Index >= 0; --Index)
	{
		FTrackedComponent& Item = Tracked[Index];
		UNiagaraComponent* Component = Item.Component.Get();
		if (!IsValid(Component))
		{
			Tracked.RemoveAtSwap(Index);
			continue;
		}

		if (Item.bNeedsManualStop && !Item.bStopped && (Now - Item.SpawnTime) >= LoopLifetime)
		{
			Component->Deactivate();
			++TotalManualStopped;
			if (bDestroyLoopComponents)
			{
				Component->DestroyComponent();
				Tracked.RemoveAtSwap(Index);
			}
			else
			{
				Item.bStopped = true;
			}
		}
	}
}

void AMetropiaNiagaraStressTestActor::FinishLoops()
{
	for (int32 Index = Tracked.Num() - 1; Index >= 0; --Index)
	{
		FTrackedComponent& Item = Tracked[Index];
		UNiagaraComponent* Component = Item.Component.Get();
		if (!IsValid(Component))
		{
			Tracked.RemoveAtSwap(Index);
			continue;
		}
		if (!Item.bNeedsManualStop || Item.bStopped)
		{
			continue;
		}

		Component->Deactivate();
		++TotalManualStopped;
		if (bDestroyLoopComponents)
		{
			Component->DestroyComponent();
			Tracked.RemoveAtSwap(Index);
		}
		else
		{
			Item.bStopped = true;
		}
	}
}

void AMetropiaNiagaraStressTestActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Now = FPlatformTime::Seconds();

	// 부착 스폰의 대상이 계속 돌게 한다.
	if (IsValid(Mover))
	{
		const float Angle = static_cast<float>(Now) * 1.5f;
		Mover->SetRelativeLocation(FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * SpawnRadius * 0.5f);
	}

	if (State == EState::Idle)
	{
		return;
	}

	if (State == EState::Running)
	{
		SpawnAccumulator += DeltaSeconds * SpawnsPerSecond;
		const int32 Whole = FMath::FloorToInt(SpawnAccumulator);
		SpawnAccumulator -= Whole;
		int32 Count = FMath::Min(Whole, MaxSpawnsPerTick);
		while (Count-- > 0)
		{
			SpawnOne();
		}

		if (ForceGCInterval > 0.f && (Now - LastGCTime) >= ForceGCInterval)
		{
			ForceGC();
		}

		if (DurationSeconds > 0.f && (Now - RunStartTime) >= DurationSeconds)
		{
			StopStress();
		}
	}

	TickTracked(Now);

	if (State == EState::Draining && (Now - DrainStartTime) >= DrainSeconds)
	{
		ForceGC();
		State = EState::Settling;
		DrainStartTime = Now;
	}
	else if (State == EState::Settling && (Now - DrainStartTime) >= SettleSeconds)
	{
		FinalizeDrain();
		return;
	}

	if ((Now - LastReportTime) >= ReportInterval)
	{
		Report(Now);
		LastReportTime = Now;
	}
}

void AMetropiaNiagaraStressTestActor::Report(double Now)
{
	int32 Valid = 0;
	int32 Total = 0;
	CountNiagaraObjects(Valid, Total);

	int32 Stale = 0;
	for (const FTrackedComponent& Item : Tracked)
	{
		if (Item.Component.IsValid() && (Now - Item.SpawnTime) > StaleSeconds)
		{
			++Stale;
		}
	}

	const double MemMB = GetUsedPhysicalMB();
	PeakMemMB = FMath::Max(PeakMemMB, MemMB);
	const double Elapsed = Now - RunStartTime;
	const double DeltaMB = MemMB - BaselineMemMB;
	const double PerMin = (MemMB - MemAtLastReport) * (60.0 / FMath::Max(Now - LastReportTime, 0.001));
	MemAtLastReport = MemMB;

	const TCHAR* StateName = State == EState::Running ? TEXT("RUN") : State == EState::Draining ? TEXT("DRAIN") : TEXT("SETTLE");

	const FString Line = FString::Printf(
		TEXT("[%s %6.1fs] Mem=%.1fMB (기준대비 %+.1f, 피크 %.1f, 구간 %+.1f MB/분) | NiagaraComp 유효=%d 전체=%d (기준 전체 %d) | 추적중=%d 수명초과=%d | 스폰=%lld 실패=%lld 수동정지=%lld"),
		StateName, Elapsed, MemMB, DeltaMB, PeakMemMB, PerMin, Valid, Total, BaselineNiagaraTotal, Tracked.Num(), Stale,
		TotalSpawned, TotalFailed, TotalManualStopped);
	UE_LOG(LogMetropiaNiagaraStress, Display, TEXT("%s"), *Line);

	if (bShowOnScreen && GEngine)
	{
		const FString Screen = FString::Printf(
			TEXT("NIAGARA STRESS [%s] path=%s attach=%s rate=%.0f/s gc=%.0fs destroyLoops=%d\nMem %.1f MB (vs base %+.1f, peak %.1f) | %+.1f MB/min\nNiagaraComp valid %d / total %d (base %d) | tracked %d stale %d\nspawned %lld  failed %lld  manualStop %lld"),
			StateName, *UEnum::GetValueAsString(SpawnPath), *UEnum::GetValueAsString(AttachMode), SpawnsPerSecond, ForceGCInterval,
			bDestroyLoopComponents ? 1 : 0, MemMB, DeltaMB, PeakMemMB, PerMin, Valid, Total, BaselineNiagaraTotal,
			Tracked.Num(), Stale, TotalSpawned, TotalFailed, TotalManualStopped);
		GEngine->AddOnScreenDebugMessage(OnScreenKey, ReportInterval * 1.5f, FColor::Cyan, Screen);
	}

	WriteCsvRow(FString::Printf(TEXT("%.1f,%s,%.2f,%.2f,%d,%d,%d,%d,%lld,%lld,%lld,%s,%s\n"),
		Elapsed, StateName, MemMB, DeltaMB, Valid, Total, Tracked.Num(), Stale, TotalSpawned, TotalFailed, TotalManualStopped,
		*UEnum::GetValueAsString(SpawnPath), *UEnum::GetValueAsString(AttachMode)));
}

void AMetropiaNiagaraStressTestActor::FinalizeDrain()
{
	const double Now = FPlatformTime::Seconds();
	int32 Valid = 0;
	int32 Total = 0;
	CountNiagaraObjects(Valid, Total);

	const double MemMB = GetUsedPhysicalMB();
	UE_LOG(LogMetropiaNiagaraStress, Display,
		TEXT("FINAL(GC 후) Mem=%.1fMB (기준대비 %+.1f, 피크 %.1f) | NiagaraComp 유효=%d 전체=%d (기준 전체 %d, 증가 %+d) | 추적중=%d | 총 스폰=%lld"),
		MemMB, MemMB - BaselineMemMB, PeakMemMB, Valid, Total, BaselineNiagaraTotal, Total - BaselineNiagaraTotal,
		Tracked.Num(), TotalSpawned);
	UE_LOG(LogMetropiaNiagaraStress, Display,
		TEXT("판정 가이드: GC 후 NiagaraComp 전체가 기준으로 돌아오면 컴포넌트 누수 없음(메모리는 풀/셰이더/캐시 증가일 수 있음). 안 돌아오면 누군가 컴포넌트 참조를 쥐고 있음."));

	if (bShowOnScreen && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(OnScreenKey, 30.f, FColor::Green,
			FString::Printf(TEXT("NIAGARA STRESS finished (after GC)\nMem %.1f MB (vs base %+.1f MB)\nNiagaraComp total %d (base %d, %+d) | spawned %lld"),
				MemMB, MemMB - BaselineMemMB, Total, BaselineNiagaraTotal, Total - BaselineNiagaraTotal, TotalSpawned));
	}

	WriteCsvRow(FString::Printf(TEXT("%.1f,FINAL,%.2f,%.2f,%d,%d,%d,0,%lld,%lld,%lld,%s,%s\n"),
		Now - RunStartTime, MemMB, MemMB - BaselineMemMB, Valid, Total, Tracked.Num(), TotalSpawned, TotalFailed, TotalManualStopped,
		*UEnum::GetValueAsString(SpawnPath), *UEnum::GetValueAsString(AttachMode)));

	State = EState::Idle;
}

void AMetropiaNiagaraStressTestActor::OpenCsv()
{
	if (!bWriteCsv)
	{
		CsvPath.Reset();
		return;
	}

	CsvPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("NiagaraStress"),
		FString::Printf(TEXT("NiagaraStress_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))));
	WriteCsvRow(TEXT("Seconds,State,MemMB,DeltaMB,NiagaraValid,NiagaraTotal,Tracked,Stale,Spawned,Failed,ManualStopped,Path,Attach\n"));
	UE_LOG(LogMetropiaNiagaraStress, Display, TEXT("CSV: %s"), *FPaths::ConvertRelativePathToFull(CsvPath));
}

void AMetropiaNiagaraStressTestActor::WriteCsvRow(const FString& Row) const
{
	if (CsvPath.IsEmpty())
	{
		return;
	}
	FFileHelper::SaveStringToFile(Row, *CsvPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

bool AMetropiaNiagaraStressTestActor::ApplyConsoleCommand(const TArray<FString>& Args)
{
	if (Args.IsEmpty() || Args[0] == TEXT("status"))
	{
		Report(FPlatformTime::Seconds());
		return true;
	}

	const FString& Command = Args[0];
	const FString Value = Args.IsValidIndex(1) ? Args[1] : FString();

	if (Command == TEXT("start"))
	{
		StartStress();
	}
	else if (Command == TEXT("stop"))
	{
		StopStress();
	}
	else if (Command == TEXT("reset"))
	{
		ResetBaseline();
	}
	else if (Command == TEXT("gc"))
	{
		ForceGC();
	}
	else if (Command == TEXT("path"))
	{
		SpawnPath = Value.StartsWith(TEXT("pool"), ESearchCase::IgnoreCase)
			? EMetropiaNiagaraStressPath::PooledAutoRelease
			: EMetropiaNiagaraStressPath::Subsystem;
	}
	else if (Command == TEXT("attach"))
	{
		AttachMode = Value.StartsWith(TEXT("attached"), ESearchCase::IgnoreCase) ? EMetropiaNiagaraStressAttach::Attached
			: Value.StartsWith(TEXT("both"), ESearchCase::IgnoreCase) ? EMetropiaNiagaraStressAttach::Both
			: EMetropiaNiagaraStressAttach::AtLocation;
	}
	else if (Command == TEXT("rate"))
	{
		SpawnsPerSecond = FMath::Max(0.1f, FCString::Atof(*Value));
	}
	else if (Command == TEXT("destroyloops"))
	{
		bDestroyLoopComponents = FCString::Atoi(*Value) != 0;
	}
	else if (Command == TEXT("gcinterval"))
	{
		ForceGCInterval = FMath::Max(0.f, FCString::Atof(*Value));
	}
	else if (Command == TEXT("lifetime"))
	{
		LoopLifetime = FMath::Max(0.1f, FCString::Atof(*Value));
	}
	else
	{
		return false;
	}

	UE_LOG(LogMetropiaNiagaraStress, Display,
		TEXT("설정: rate=%.1f/s path=%s attach=%s loopLifetime=%.1fs destroyLoops=%d forceGC=%.1fs"),
		SpawnsPerSecond, *UEnum::GetValueAsString(SpawnPath), *UEnum::GetValueAsString(AttachMode), LoopLifetime,
		bDestroyLoopComponents ? 1 : 0, ForceGCInterval);
	return true;
}
