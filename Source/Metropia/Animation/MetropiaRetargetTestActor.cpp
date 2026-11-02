#include "MetropiaRetargetTestActor.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "MetropiaRetargetTestAnimInstance.h"
#include "Retargeter/IKRetargeter.h"

AMetropiaRetargetTestActor::AMetropiaRetargetTestActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	SourceMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SourceMesh"));
	SourceMesh->SetupAttachment(Root);
	// 캐릭터는 +X를 본다. +X쪽에서 -X를 보면 +Y가 왼쪽이라, 원본(왼쪽) / 타깃 S(가운데) / 타깃 L(오른쪽) 순으로 보인다.
	SourceMesh->SetRelativeLocation(FVector(0.0, 120.0, 0.0));
	SourceMesh->SetRelativeRotation(FRotator(0.0, -90.0, 0.0));
	SourceMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	SourceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SourceMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	TargetMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("TargetMesh"));
	TargetMesh->SetupAttachment(Root);
	TargetMesh->SetRelativeLocation(FVector(0.0, 0.0, 0.0));
	TargetMesh->SetRelativeRotation(FRotator(0.0, -90.0, 0.0));
	TargetMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	TargetMesh->SetAnimInstanceClass(UMetropiaRetargetTestAnimInstance::StaticClass());
	TargetMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TargetMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	TargetMeshL = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("TargetMeshL"));
	TargetMeshL->SetupAttachment(Root);
	TargetMeshL->SetRelativeLocation(FVector(0.0, -120.0, 0.0));
	TargetMeshL->SetRelativeRotation(FRotator(0.0, -90.0, 0.0));
	TargetMeshL->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	TargetMeshL->SetAnimInstanceClass(UMetropiaRetargetTestAnimInstance::StaticClass());
	TargetMeshL->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TargetMeshL->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

void AMetropiaRetargetTestActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyMeshes();
}

void AMetropiaRetargetTestActor::ApplyMeshes()
{
	// 같은 메시를 다시 넣으면 애님 인스턴스가 재생성되므로 바뀔 때만 넣는다.
	if (SourceMesh->GetSkeletalMeshAsset() != SourceSkeletalMesh)
	{
		SourceMesh->SetSkeletalMeshAsset(SourceSkeletalMesh);
	}
	if (TargetMesh->GetSkeletalMeshAsset() != TargetSkeletalMesh)
	{
		TargetMesh->SetSkeletalMeshAsset(TargetSkeletalMesh);
	}
	if (TargetMeshL->GetSkeletalMeshAsset() != TargetSkeletalMeshL)
	{
		TargetMeshL->SetSkeletalMeshAsset(TargetSkeletalMeshL);
	}
}

void AMetropiaRetargetTestActor::BeginPlay()
{
	Super::BeginPlay();

	ApplyMeshes();

	for (USkeletalMeshComponent* Target : GetActiveTargets())
	{
		// 리타게터는 원본이 먼저 틱해 최신 포즈를 만든 뒤 복사해야 한다.
		Target->AddTickPrerequisiteComponent(SourceMesh);

		if (!Target->GetAnimInstance())
		{
			Target->InitAnim(true);
		}
		if (UMetropiaRetargetTestAnimInstance* Instance = GetTargetAnimInstance(Target))
		{
			Instance->SetRetargetSource(Retargeter, SourceMesh);
		}
	}

	BindKeys();

	if (Animations.IsValidIndex(StartIndex))
	{
		PlayAnimationAt(StartIndex);
	}
	else if (Animations.Num() > 0)
	{
		PlayAnimationAt(0);
	}
}

void AMetropiaRetargetTestActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GEngine)
	{
		GEngine->RemoveOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()));
	}
	Super::EndPlay(EndPlayReason);
}

void AMetropiaRetargetTestActor::BindKeys()
{
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (!Controller)
	{
		return;
	}

	EnableInput(Controller);
	if (!InputComponent)
	{
		return;
	}

	// 화살표/WASD는 기본 폰(DefaultPawn) 이동이 쓰므로 겹치지 않는 키를 쓴다.
	InputComponent->BindKey(EKeys::N, IE_Pressed, this, &AMetropiaRetargetTestActor::NextAnimation);
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &AMetropiaRetargetTestActor::PreviousAnimation);
	InputComponent->BindKey(EKeys::RightBracket, IE_Pressed, this, &AMetropiaRetargetTestActor::NextAnimationBig);
	InputComponent->BindKey(EKeys::LeftBracket, IE_Pressed, this, &AMetropiaRetargetTestActor::PreviousAnimationBig);
	InputComponent->BindKey(EKeys::P, IE_Pressed, this, &AMetropiaRetargetTestActor::TogglePause);
	InputComponent->BindKey(EKeys::L, IE_Pressed, this, &AMetropiaRetargetTestActor::ToggleLoop);
	InputComponent->BindKey(EKeys::I, IE_Pressed, this, &AMetropiaRetargetTestActor::ReinitializeRetargeter);
}

void AMetropiaRetargetTestActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Animations.Num() > 0 && bAutoAdvance && !bLoop && !bPaused && !SourceMesh->IsPlaying())
	{
		NextAnimation();
	}

	if (bShowScreenInfo)
	{
		ShowScreenInfo();
	}
}

void AMetropiaRetargetTestActor::PlayAnimationAt(int32 Index)
{
	if (Animations.IsEmpty())
	{
		return;
	}

	CurrentIndex = FMath::Clamp(Index, 0, Animations.Num() - 1);
	UAnimSequenceBase* Animation = Animations[CurrentIndex];
	if (!IsValid(Animation))
	{
		return;
	}

	SourceMesh->PlayAnimation(Animation, bLoop);
	SourceMesh->SetPlayRate(PlayRate);
	SourceMesh->bPauseAnims = bPaused;
}

void AMetropiaRetargetTestActor::StepAnimation(int32 Delta)
{
	const int32 Count = Animations.Num();
	if (Count > 0)
	{
		// 처음/끝에서 반대편으로 이어진다.
		PlayAnimationAt(((CurrentIndex + Delta) % Count + Count) % Count);
	}
}

void AMetropiaRetargetTestActor::NextAnimation()
{
	StepAnimation(1);
}

void AMetropiaRetargetTestActor::PreviousAnimation()
{
	StepAnimation(-1);
}

void AMetropiaRetargetTestActor::NextAnimationBig()
{
	StepAnimation(10);
}

void AMetropiaRetargetTestActor::PreviousAnimationBig()
{
	StepAnimation(-10);
}

void AMetropiaRetargetTestActor::TogglePause()
{
	bPaused = !bPaused;
	SourceMesh->bPauseAnims = bPaused;
}

void AMetropiaRetargetTestActor::ToggleLoop()
{
	bLoop = !bLoop;
	PlayAnimationAt(FMath::Max(CurrentIndex, 0));
}

void AMetropiaRetargetTestActor::ReinitializeRetargeter()
{
	for (USkeletalMeshComponent* Target : GetActiveTargets())
	{
		if (UMetropiaRetargetTestAnimInstance* Instance = GetTargetAnimInstance(Target))
		{
			Instance->SetRetargetSource(Retargeter, SourceMesh);
		}
	}
}

bool AMetropiaRetargetTestActor::IsRetargeterReady() const
{
	const TArray<USkeletalMeshComponent*> Targets = GetActiveTargets();
	for (const USkeletalMeshComponent* Target : Targets)
	{
		if (!IsTargetReady(Target))
		{
			return false;
		}
	}
	return Targets.Num() > 0;
}

bool AMetropiaRetargetTestActor::IsTargetReady(const USkeletalMeshComponent* Target) const
{
	const UMetropiaRetargetTestAnimInstance* Instance = GetTargetAnimInstance(Target);
	return Instance && Instance->IsRetargeterReady();
}

TArray<USkeletalMeshComponent*> AMetropiaRetargetTestActor::GetActiveTargets() const
{
	TArray<USkeletalMeshComponent*> Targets;
	for (USkeletalMeshComponent* Candidate : { TargetMesh.Get(), TargetMeshL.Get() })
	{
		if (Candidate && Candidate->GetSkeletalMeshAsset())
		{
			Targets.Add(Candidate);
		}
	}
	return Targets;
}

UMetropiaRetargetTestAnimInstance* AMetropiaRetargetTestActor::GetTargetAnimInstance(const USkeletalMeshComponent* Target) const
{
	return Target ? Cast<UMetropiaRetargetTestAnimInstance>(Target->GetAnimInstance()) : nullptr;
}

void AMetropiaRetargetTestActor::ShowScreenInfo() const
{
	if (!GEngine)
	{
		return;
	}

	FString RetargetState;
	FColor Color = FColor::Green;
	if (!Retargeter)
	{
		RetargetState = TEXT("Retargeter 에셋이 비어 있다");
		Color = FColor::Red;
	}
	else if (!IsRetargeterReady())
	{
		FString NotReady;
		for (const USkeletalMeshComponent* Target : GetActiveTargets())
		{
			if (!IsTargetReady(Target))
			{
				NotReady += FString::Printf(TEXT(" %s"), *GetNameSafe(Target->GetSkeletalMeshAsset()));
			}
		}
		RetargetState = FString::Printf(TEXT("초기화 실패:%s - 소스/타깃 IK Rig와 메시가 맞는지, 출력 로그(LogIKRig)를 본다"), *NotReady);
		Color = FColor::Red;
	}
	else
	{
		FString Names;
		for (const USkeletalMeshComponent* Target : GetActiveTargets())
		{
			Names += FString::Printf(TEXT(" %s"), *GetNameSafe(Target->GetSkeletalMeshAsset()));
		}
		RetargetState = FString::Printf(TEXT("OK (%s)%s"), *Retargeter->GetName(), *Names);
	}

	const UAnimSequenceBase* Current = Animations.IsValidIndex(CurrentIndex) ? Animations[CurrentIndex].Get() : nullptr;
	const float Length = Current ? Current->GetPlayLength() : 0.f;
	const float Position = SourceMesh->GetPosition();

	const FString Text = FString::Printf(
		TEXT("[Retarget Test] %d/%d  %s\n시간 %.2f / %.2f  배속 %.2f  루프 %s  %s\n리타게터: %s\nN 다음 / B 이전 / ] [ 10개씩 / P 정지 / L 루프 / I 리타게터 다시 초기화"),
		CurrentIndex + 1, Animations.Num(), *GetNameSafe(Current),
		Position, Length, PlayRate, bLoop ? TEXT("ON") : TEXT("OFF"), bPaused ? TEXT("[정지]") : TEXT(""),
		*RetargetState);
	GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 0.f, Color, Text);
}
