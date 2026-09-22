/*
 * [250805] 깨어나기 전 상태일때 상호작용 위젯을 띄움.
 */

#include "MetropiaEnemyMimicChest.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Metropia/AI/MetropiaEnemyAIControllerBase.h"
#include "Metropia/Components/UI/Common/Interaction/MetropiaInteractionIconComponent.h"
#include "Metropia/UI/Character/MetropiaCharacterHealthBar.h"

AMetropiaEnemyMimicChest::AMetropiaEnemyMimicChest()
{
	bCanBleed = false;
	HealthBarWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarWidgetComponent"));
	HealthBarWidgetComponent->SetupAttachment(GetCapsuleComponent());
	InteractionIconComponent = CreateDefaultSubobject<UMetropiaInteractionIconComponent>(TEXT("InteractionIconComponent"));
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
