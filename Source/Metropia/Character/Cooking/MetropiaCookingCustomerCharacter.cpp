/*
* [260923] 손님 테이블 도착 시 주문 정보를 델리게이트로 전달
* [260923] 착석 완료 델리게이트를 TODO 위치에서 실행
* [260923] 손님 종료 시 착석 완료 델리게이트 정리
* [260923] 주문·퇴장 이벤트에 손님 참조 전달
* [260923] 인내심 타이머의 남은 비율 계산
* @date 2026-09-23
*/

#include "MetropiaCookingCustomerCharacter.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "ItemSubsystem/Inv_ItemSubsystemTypes.h"
#include "Metropia/Actor/Cooking/MeropiaCookingCustomerTableActor.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/AI/MetropiaCustomerAIController.h"
#include "Metropia/Components/Character/MetropiaFootstepDustComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Cooking/WorldIconWidget.h"

namespace MetropiaCookingCustomerAnimation
{
	// SampleModel_Skeleton용 MyAlice_ 세트. Eating 전용 애님이 없어 Interaction_Loop로 대체한다.
	const TCHAR* IdlePath = TEXT("/Game/Assets/Characters/MyAlice/Animations/MyAlice_MM_Idle.MyAlice_MM_Idle");
	const TCHAR* MovePath = TEXT("/Game/Assets/Characters/MyAlice/Animations/MyAlice_MF_Unarmed_Walk_Fwd.MyAlice_MF_Unarmed_Walk_Fwd");
	const TCHAR* EatingPath = TEXT("/Game/Assets/Characters/MyAlice/Animations/MyAlice_Interaction_Loop.MyAlice_Interaction_Loop");
}

AMetropiaCookingCustomerCharacter::AMetropiaCookingCustomerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned; // 스폰된 폰도 빙의하게 한다

	// 이동방향으로 몸 돌아가기
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	OrderViewerWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("OrderIconWidget"));
	OrderViewerWidget->SetupAttachment(GetMesh());

	EmoteViewerWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("EmoteIconWidget"));
	EmoteViewerWidget->SetupAttachment(GetMesh());

	FootstepDustComponent = CreateDefaultSubobject<UMetropiaFootstepDustComponent>("FootstepDustComponent");

	// 기본 애님을 코드에서 잡아둬 BP 지정 없이도 바로 동작하게 한다.
	// 다른 애님을 쓰려면 BP의 Animation 카테고리에서 덮어쓰면 된다.
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> IdleFinder(MetropiaCookingCustomerAnimation::IdlePath);
	if (IdleFinder.Succeeded())
	{
		IdleAnimation = IdleFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> MoveFinder(MetropiaCookingCustomerAnimation::MovePath);
	if (MoveFinder.Succeeded())
	{
		MoveAnimation = MoveFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> EatingFinder(MetropiaCookingCustomerAnimation::EatingPath);
	if (EatingFinder.Succeeded())
	{
		EatingAnimation = EatingFinder.Object;
	}
}

void AMetropiaCookingCustomerCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	if (OrderViewerWidget)
	{
		OrderViewerWidget->SetVisibility(false);
	}

	if (EmoteViewerWidget)
	{
		EmoteViewerWidget->SetVisibility(false);
	}

	// 애님 블루프린트를 두지 않고 시퀀스를 직접 재생한다. BP에 저장된 애니메이션 모드를
	// 덮어써야 하므로 생성자가 아니라 BeginPlay에서 설정한다.
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	}

	RefreshAnimation();
}

void AMetropiaCookingCustomerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// AI 이동은 시작/정지를 알려주지 않으므로 매 프레임 속도로 판정한다.
	// 실제 교체는 대상이 바뀔 때만 일어난다.
	RefreshAnimation();
}

bool AMetropiaCookingCustomerCharacter::TryReceiveItem_Implementation(AActor* ItemActor)
{
	if (!ItemActor)
	{
		return false;
	}
	
	AMeropiaCookingItemActor* RecivedItem = Cast<AMeropiaCookingItemActor>(ItemActor);
	
	// UE_LOG(LogTemp, Warning, TEXT("%s !!!!!"), *ItemActor->GetActorLabel());
	
	return true;
}

void AMetropiaCookingCustomerCharacter::StartEatingAnimation()
{
	bIsEating = true;
	RefreshAnimation();
}

void AMetropiaCookingCustomerCharacter::StopEatingAnimation()
{
	bIsEating = false;
	RefreshAnimation();
}

void AMetropiaCookingCustomerCharacter::RefreshAnimation()
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!IsValid(MeshComponent))
	{
		return;
	}

	UAnimSequenceBase* DesiredAnimation = nullptr;
	if (bIsEating && IsValid(EatingAnimation))
	{
		// 식사는 이동/대기보다 우선한다. 애님이 비어 있으면 아래 기본 판정으로 떨어뜨려
		// 손님이 무동작으로 굳지 않게 한다.
		DesiredAnimation = EatingAnimation;
	}
	else
	{
		const bool bIsMoving = GetVelocity().SizeSquared2D() > FMath::Square(MoveAnimationSpeedThreshold);
		DesiredAnimation = bIsMoving ? MoveAnimation : IdleAnimation;
	}

	if (DesiredAnimation == CurrentAnimation)
	{
		return;
	}

	CurrentAnimation = DesiredAnimation;

	if (IsValid(DesiredAnimation))
	{
		MeshComponent->PlayAnimation(DesiredAnimation, /*bLooping=*/true);
	}
	else
	{
		MeshComponent->Stop();
	}
}

void AMetropiaCookingCustomerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OnCustomerDespawnDelegate.Broadcast(this);
	OnCustomerDespawnDelegate.Clear();
	OnCustomerReachedTableSignature.Clear();
	OnCustomerLeavedTableSignature.Clear();
	
	Super::EndPlay(EndPlayReason);
}

void AMetropiaCookingCustomerCharacter::StartPatienceTimer()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(PatienceTimerHandle, this,
			&ThisClass::OnPatienceExpired, Order.PatientSecond);
	}
}

float AMetropiaCookingCustomerCharacter::GetRemainingPatienceRatio() const
{
	if (State == EMetropiaCookingCustomerState::MovingToTable)
	{
		return 1.0f;
	}

	if (State != EMetropiaCookingCustomerState::Waiting || Order.PatientSecond <= 0.0f)
	{
		return 0.0f;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World) || !World->GetTimerManager().IsTimerActive(PatienceTimerHandle))
	{
		return 0.0f;
	}

	return FMath::Clamp(World->GetTimerManager().GetTimerRemaining(PatienceTimerHandle) / Order.PatientSecond, 0.0f, 1.0f);
}

FMetropiaCookingOrderDef AMetropiaCookingCustomerCharacter::GetOrder() const
{
	return Order;
}

void AMetropiaCookingCustomerCharacter::SetOrder(const FMetropiaCookingOrderDef& NewOrder)
{
	Order = NewOrder;
	
	SetOrderWidgetImage();
}

bool AMetropiaCookingCustomerCharacter::CheckOrder(FName ItemID) const
{
	if (!Order.ItemActor) return false;

	// TSubclassOf이므로 CDO에서 Manifest를 읽는다
	AMetropiaItemActor* DefaultItemActor = GetDefaultItemActor();
	if (!IsValid(DefaultItemActor) || !IsValid(DefaultItemActor->GetItemComponent()))
	{
		return false;
	}

	const FInv_ItemManifest Manifest = DefaultItemActor->GetItemComponent()->GetItemManifest();

	const FInv_ItemBridgeFragment* BridgeFragment = Manifest.GetFragmentOfType<FInv_ItemBridgeFragment>();
	return BridgeFragment && BridgeFragment->GetExternalItemId() == ItemID;
}

EMetropiaCookingCustomerState AMetropiaCookingCustomerCharacter::GetState() const
{
	return State;
}

void AMetropiaCookingCustomerCharacter::SetState(EMetropiaCookingCustomerState NewState)
{
	if (State != NewState)
	{
		State = NewState;
	}
}

int AMetropiaCookingCustomerCharacter::GetTargetWaitSplineIndex() const
{
	return TargetSplineIndex;
}

void AMetropiaCookingCustomerCharacter::SetTargetWaitSplineIndex(int targetIndex)
{
	TargetSplineIndex = targetIndex;
}

AMeropiaCookingCustomerTableActor* AMetropiaCookingCustomerCharacter::GetAssignedTable() const
{
	return AssignedTable.Get();
}

void AMetropiaCookingCustomerCharacter::SetAssignedTable(AMeropiaCookingCustomerTableActor* NewTable)
{
	AssignedTable = NewTable;
	SetTargetWaitSplineIndex(-1);
}

void AMetropiaCookingCustomerCharacter::LeaveTable()
{
	StopEatingAnimation();
	
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PatienceTimerHandle);
	}

	if (AMetropiaCustomerAIController* AI = Cast<AMetropiaCustomerAIController>(GetController()))
	{
		AI->MoveToSpawnPoint();
	}
	
	if (OrderViewerWidget)
	{
		OrderViewerWidget->SetVisibility(false);		
	}
	OnCustomerLeavedTableSignature.Broadcast(this, Order);
	
	AssignedTable->OnCustomerLeave();
	// AssignedTable->DecreaseNextIndex();
}

void AMetropiaCookingCustomerCharacter::SetReturnPosition(const FVector& TargetVector)
{
	ReturnLocation = TargetVector;
}

FVector AMetropiaCookingCustomerCharacter::GetReturnPosition() const
{
	return ReturnLocation;
}

void AMetropiaCookingCustomerCharacter::OnReachedTable()
{
	if (State != EMetropiaCookingCustomerState::MovingToTable)
	{
		return;
	}
	
	if (const AMeropiaCookingCustomerTableActor* Table = GetAssignedTable())
	{
		SetActorRotation(Table->GetCustomerWaitTransform().Rotator());
	}
	
	// UI 실행
	if (OrderViewerWidget)
	{
		OrderViewerWidget->SetVisibility(true); // 손님 머리위에 뜨는 위젯
	}
	OnCustomerReachedTableSignature.Broadcast(this, Order);
	
	AssignedTable->OnCustomerReached();
	// 앞 바라보기 -> WaitComponent를 사용해서 방향 값 구해서 앞 바라보게 하기
}

void AMetropiaCookingCustomerCharacter::OnReachedReturnPoint()
{
	if (State != EMetropiaCookingCustomerState::Leaving)
	{
		return;
	}
	
	// 해당 캐릭터 파괴
	this->Destroy();
}

void AMetropiaCookingCustomerCharacter::OnPatienceExpired()
{
	UE_LOG(LogTemp, Warning, TEXT("Patience Timer is Expired"));

	ShowEmote(EMetropiaCookingEmote::Angry);
	SetState(EMetropiaCookingCustomerState::Leaving);

	// AssignedTable은 TWeakObjectPtr다. 테이블이 먼저 파괴된 경우 역참조하면 크래시한다.
	if (AssignedTable.IsValid())
	{
		AssignedTable->ClearCustomer();
		LeaveTable();
	}
	else // 대기열에서 인내심이 끝난 경우
	{
		if (AMetropiaCustomerAIController* AI = Cast<AMetropiaCustomerAIController>(GetController()))
		{
			AI->MoveToSpawnPoint();
		}
	}
}

void AMetropiaCookingCustomerCharacter::SetOrderWidgetImage() const
{
	if (!OrderViewerWidget)
	{
		return;
	}
	
	AMetropiaItemActor* DefaultItemActor = GetDefaultItemActor();
	if (!IsValid(DefaultItemActor) || !IsValid(DefaultItemActor->GetItemComponent()))
	{
		return;
	}

	const FInv_ItemManifest Manifest = DefaultItemActor->GetItemComponent()->GetItemManifest();

	const FInv_ImageFragment* ImageFragment = UMetropiaBlueprintFunctionLibrary::FindIconFragmentOrNull(Manifest);
	if (!ImageFragment)
	{
		UE_LOG(LogTemp, Error, TEXT("ImageFragment is nullptr"));
		return;
	}
	
	if (UWorldIconWidget* IconWidget = Cast<UWorldIconWidget>(OrderViewerWidget->GetUserWidgetObject()))
	{
		IconWidget->SetIcon(ImageFragment->GetIcon());
	}
}

AMetropiaItemActor* AMetropiaCookingCustomerCharacter::GetDefaultItemActor() const
{
	if (!Order.ItemActor)
	{
		UE_LOG(LogTemp, Error, TEXT("%s's Order itemActor is not set"), *GetName());
		return nullptr;
	}

	return Order.ItemActor.GetDefaultObject();
}

void AMetropiaCookingCustomerCharacter::ShowEmote(const EMetropiaCookingEmote Emote)
{
	if (!IsValid(EmoteViewerWidget))
	{
		return;
	}

	const TObjectPtr<UTexture2D>* FoundIcon = EmoteIcons.Find(Emote);
	if (!FoundIcon || !IsValid(*FoundIcon))
	{
		return;   // 아이콘 미할당. 조용히 넘어간다.
	}

	UWorldIconWidget* IconWidget = Cast<UWorldIconWidget>(EmoteViewerWidget->GetUserWidgetObject());
	if (!IsValid(IconWidget))
	{
		return;
	}

	IconWidget->SetIcon(*FoundIcon);
	EmoteViewerWidget->SetVisibility(true);

	if (UWorld* World = GetWorld())
	{
		// 연달아 호출되면 표시 시간을 처음부터 다시 센다. 이전 타이머가 남아 있으면 방금
		// 바뀐 아이콘을 엉뚱한 시점에 지울 수 있으므로 먼저 지운다.
		World->GetTimerManager().ClearTimer(EmoteHideTimerHandle);

		// SetTimer는 Rate가 0 이하면 델리게이트를 걸지 않고 핸들만 무효화한 채 경고도 없이
		// 조용히 반환한다. 그대로 두면 방금 띄운 아이콘이 자동으로 숨겨지지 않고 영원히
		// 남으므로, 여기서 즉시 숨긴다.
		if (EmoteVisibleSeconds <= 0.f)
		{
			HideEmote();
			return;
		}

		World->GetTimerManager().SetTimer(
			EmoteHideTimerHandle, this, &ThisClass::HideEmote, EmoteVisibleSeconds, false);
	}
}

void AMetropiaCookingCustomerCharacter::HideEmote()
{
	if (IsValid(EmoteViewerWidget))
	{
		EmoteViewerWidget->SetVisibility(false);
	}
}
