/*
* [261023] 월드 상호작용 대상에 퀘스트 ID 컴포넌트 기본 부착
* [261023] 중복 include 정리
*/
// @date 2026-10-23
/*
 * [250805] 깨어나기 전 상태일때 상호작용 위젯을 띄움.
 */

#include "MetropiaEnemyMimicChest.h"
#include "Metropia/Components/Interaction/QuestInteractionComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameplayEffect.h"
#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "Metropia/Components/Character/MetropiaJustDodgeComponent.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionIconComponent.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "Metropia/UI/Character/MetropiaCharacterHealthBar.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AMetropiaEnemyMimicChest::AMetropiaEnemyMimicChest()
{
	QuestInteractionComponent = CreateDefaultSubobject<UQuestInteractionComponent>(TEXT("QuestInteractionComponent"));

	bCanBleed = false;
	bBlockChase = true; // 깨어나기(Wake) 전에는 Idle로 대기하며 추격하지 않는다.
	HealthBarWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarWidgetComponent"));
	HealthBarWidgetComponent->SetupAttachment(GetCapsuleComponent());
	InteractionIconComponent = CreateDefaultSubobject<UMetropiaInteractionIconComponent>(TEXT("InteractionIconComponent"));

	// 기존 조준 원과 GE_Damage를 기본값으로 두고 BP_Mimic에서 교체할 수 있다.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> WarningMaterial(
		TEXT("/Game/Visual/MI_GroundTargetCircle.MI_GroundTargetCircle"));
	if (WarningMaterial.Succeeded())
	{
		JumpWarningMaterial = WarningMaterial.Object;
	}

	static ConstructorHelpers::FClassFinder<UGameplayEffect> DamageEffect(
		TEXT("/Game/Blueprints/AbilitySystem/Metropia/Effects/GE_Damage"));
	if (DamageEffect.Succeeded())
	{
		JumpDamageEffectClass = DamageEffect.Class;
	}
}

/**
 * @brief 위장 상태로 게임을 시작합니다.
 * @details 위장 중에는 무적이라 데미지를 받지 않습니다 (MetropiaAttributeSet::PostGameplayEffectExecute 참고).
 */
void AMetropiaEnemyMimicChest::BeginPlay()
{
	Super::BeginPlay();

	SetInvulnerable(true);
	
	if (HealthBarWidgetComponent)
	{
		HealthBarWidgetComponent->SetVisibility(false);		
	}
	
	// 상호작용 위젯 띄우기
	InteractionIconComponent->SetInteractionAvailable(true);
}

/**
 * @brief F키 상호작용을 받았을 때 호출됩니다.
 * @details 사망한 뒤에는 일반 적과 동일하게 시체 루팅으로 넘깁니다(베이스 구현 위임).
 *			아직 살아있고 각성 전이면 각성시키고, 이미 각성했다면 상호작용을 소비하지 않고 false를 반환합니다.
 * @param Interactor 상호작용을 시도한 액터 (플레이어)
 * @return 이번 상호작용을 처리했으면 true
 */
bool AMetropiaEnemyMimicChest::TryWorldInteract_Implementation(AActor* Interactor)
{
	// 죽은 뒤에는 베이스(적 시체 루팅)와 동일하게 동작한다.
	if (IMetropiaCombatInterface::Execute_IsDead(this))
	{
		return false;
	}

	if (bHasWoken)
	{
		return false;
	}

	Wake();
	
	return true;
}

void AMetropiaEnemyMimicChest::ActiveHealthBar()
{
	if (!IsValid(HealthBarWidgetComponent))
	{
		return;
	}

	HealthBarWidgetComponent->InitWidget();
	UMetropiaCharacterHealthBar* HealthBar = Cast<UMetropiaCharacterHealthBar>(HealthBarWidgetComponent->GetUserWidgetObject());

	if (!IsValid(HealthBar))
	{
		return;
	}

	HealthBar->SetOwnerCharacter(this);
	HealthBarWidgetComponent->SetVisibility(true);
}

/**
 * @brief 위장을 해제하고 전투를 시작합니다.
 * @details 무적을 해제하고, AIController Blackboard의 bIsAwake를 true로 설정해
 *			BT가 위장 대기 Sequence 대신 각성 전투 Sequence로 분기하게 합니다.
 */
void AMetropiaEnemyMimicChest::Wake()
{
	if (!HasAuthority())
	{
		return;
	}

	if (bHasWoken)
	{
		return;
	}

	AMetropiaEnemyAIControllerBase* AIController = Cast<AMetropiaEnemyAIControllerBase>(GetController());
	if (!AIController)
	{
		return;
	}
	
	if (!AIController->RunBehaviorTreeAsset()) // BT 실행시작
	{
		return;
	}
	
	UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent();
	if (!Blackboard)
	{
		return;
	}

	Blackboard->SetValueAsBool(TEXT("IsAwake"), true);
	SetChaseBlocked(false); // 깨어났으므로 Chase 차단을 풀고 바로 추격한다.
	AIController->ReevaluateSight(); // 시야 재평가

	bHasWoken = true;
	ActiveHealthBar();
	SetInvulnerable(false);
	
	// 상호작용 위젯 제거
	InteractionIconComponent->SetInteractionAvailable(false);
}

void AMetropiaEnemyMimicChest::Sleep()
{
	if (!HasAuthority() || !bHasWoken)
	{
		return;
	}

	AMetropiaEnemyAIControllerBase* AIController = Cast<AMetropiaEnemyAIControllerBase>(GetController());

	if (!AIController)
	{
		return;
	}

	if (UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent())
	{
		Blackboard->SetValueAsBool(TEXT("IsAwake"), false);
		Blackboard->ClearValue(AIController->GetPlayerKeyName());
	}

	AIController->StopAILogic();

	bHasWoken = false;
	SetInvulnerable(true);

	HealthBarWidgetComponent->SetVisibility(false);
	InteractionIconComponent->SetInteractionAvailable(true);
}

bool AMetropiaEnemyMimicChest::IsWake()
{
	return bHasWoken;
}

void AMetropiaEnemyMimicChest::StartJumpWarning(const FVector& GroundLocation, float Duration)
{
	UWorld* World = GetWorld();
	if (!HasAuthority() || !World || !IsValid(JumpWarningMaterial) || JumpDamageRadius <= 0.f)
	{
		return;
	}

	const AGameStateBase* GameState = World->GetGameState();
	const float ServerStartTime = GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
	MulticastStartJumpWarning(GroundLocation, FMath::Max(0.f, Duration), ServerStartTime);
}

void AMetropiaEnemyMimicChest::StopJumpWarning()
{
	if (HasAuthority())
	{
		MulticastStopJumpWarning();
	}
}

void AMetropiaEnemyMimicChest::MulticastStartJumpWarning_Implementation(
	const FVector& GroundLocation, float Duration, float ServerStartTime)
{
	ClearJumpWarning();
	if (GetNetMode() == NM_DedicatedServer || !IsValid(JumpWarningMaterial))
	{
		return;
	}

	JumpWarningDecal = NewObject<UDecalComponent>(this);
	JumpWarningDecal->SetDecalMaterial(JumpWarningMaterial);
	JumpWarningDecal->SetUsingAbsoluteScale(true);
	JumpWarningDecal->DecalSize = FVector(JumpWarningProjectionDepth, JumpWarningStartRadius, JumpWarningStartRadius);
	JumpWarningDecal->RegisterComponentWithWorld(GetWorld());
	JumpWarningDecal->SetWorldLocationAndRotation(
		GroundLocation + FVector(0.f, 0.f, 4.f), FRotator(-90.f, 0.f, 0.f));

	JumpWarningDuration = Duration;
	JumpWarningStartTime = ServerStartTime;
	UpdateJumpWarning();
	if (Duration > KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().SetTimer(
			JumpWarningTimerHandle, this, &ThisClass::UpdateJumpWarning, 0.016f, true);
	}
}

void AMetropiaEnemyMimicChest::MulticastStopJumpWarning_Implementation()
{
	ClearJumpWarning();
}

void AMetropiaEnemyMimicChest::UpdateJumpWarning()
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(JumpWarningDecal))
	{
		return;
	}

	const AGameStateBase* GameState = World->GetGameState();
	const float Now = GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
	const float Alpha = JumpWarningDuration > KINDA_SMALL_NUMBER
		? FMath::Clamp((Now - JumpWarningStartTime) / JumpWarningDuration, 0.f, 1.f)
		: 1.f;
	const float StartRadius = FMath::Min(FMath::Max(0.f, JumpWarningStartRadius), JumpDamageRadius);
	const float Radius = FMath::Lerp(StartRadius, JumpDamageRadius, Alpha);
	JumpWarningDecal->DecalSize = FVector(FMath::Max(1.f, JumpWarningProjectionDepth), Radius, Radius);
	JumpWarningDecal->MarkRenderStateDirty();

	if (Alpha >= 1.f)
	{
		GetWorldTimerManager().ClearTimer(JumpWarningTimerHandle);
	}
}

void AMetropiaEnemyMimicChest::ClearJumpWarning()
{
	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(JumpWarningTimerHandle);
	}
	if (IsValid(JumpWarningDecal))
	{
		JumpWarningDecal->DestroyComponent();
	}
	JumpWarningDecal = nullptr;
}

void AMetropiaEnemyMimicChest::ApplyJumpLandingDamage(const FVector& ImpactLocation)
{
	if (!HasAuthority() || JumpDamageRadius <= 0.f || JumpDamage <= 0.f ||
		!JumpDamageEffectClass || IMetropiaCombatInterface::Execute_IsDead(this))
	{
		return;
	}

	UWorld* World = GetWorld();
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponent();
	if (!World || !SourceASC)
	{
		return;
	}

	const FGameplayTag DamageTag = FGameplayTag::RequestGameplayTag(FName(TEXT("Damage.Physical")), false);
	if (!DamageTag.IsValid())
	{
		return;
	}

	FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
	EffectContext.AddSourceObject(this);
	FGameplayEffectSpecHandle DamageSpec = SourceASC->MakeOutgoingSpec(JumpDamageEffectClass, 1.f, EffectContext);
	if (!DamageSpec.IsValid())
	{
		return;
	}
	UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(DamageSpec, DamageTag, JumpDamage);
	UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
		DamageSpec, FMetropiaGameplayTags::Get().Damage_CriticalMultiplier, 1.f);

	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MetropiaMimicJumpDamage), false);
	QueryParams.AddIgnoredActor(this);

	// 구 오버랩은 후보 검색에 쓰고, 바닥 원과 일치하는 수평 거리로 최종 판정한다.
	const float VerticalTolerance = FMath::Max(0.f, JumpDamageVerticalTolerance);
	const float QueryRadius = FMath::Sqrt(FMath::Square(JumpDamageRadius) + FMath::Square(VerticalTolerance));
	if (!World->OverlapMultiByObjectType(
		Overlaps, ImpactLocation, FQuat::Identity, ObjectQueryParams,
		FCollisionShape::MakeSphere(QueryRadius), QueryParams))
	{
		return;
	}

	TSet<AActor*> DamagedActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!IsValid(Target) || Target == this || Target->IsA<AMetropiaEnemyCharacterBase>() ||
			DamagedActors.Contains(Target) ||
			FVector::DistSquared2D(ImpactLocation, Target->GetActorLocation()) > FMath::Square(JumpDamageRadius) ||
			FMath::Abs(Target->GetActorLocation().Z - ImpactLocation.Z) > VerticalTolerance ||
			!Target->Implements<UMetropiaCombatInterface>() ||
			IMetropiaCombatInterface::Execute_IsDead(Target))
		{
			continue;
		}

		const UMetropiaJustDodgeComponent* JustDodge =
			Target->FindComponentByClass<UMetropiaJustDodgeComponent>();
		if (JustDodge && JustDodge->IsDodgingAttacker(this))
		{
			continue;
		}

		UAbilitySystemComponent* TargetASC =
			UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
		if (!TargetASC)
		{
			continue;
		}

		DamagedActors.Add(Target);
		SourceASC->ApplyGameplayEffectSpecToTarget(*DamageSpec.Data.Get(), TargetASC);
	}
}
