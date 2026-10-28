/*
* [261021] 몸체 호버·클릭을 공통 주문 컨트롤러에 전달하고 호버 시 스텐실 값을 바꿔 스크린 스페이스 외곽선 적용
* @date 2026-10-21
*/

/*
* [261020] 이모트 표시 시 주문 위젯 즉시 숨김 및 팝업 애니메이션 재생
* @date 2026-10-20
*/

/*
* [261014] 모자(Crowd_Cap)를 HatSpawnChance 확률로만 머리 소켓에 붙이고, 탈락하면 모자와 아웃라인을 제거
* @date 2026-10-14
* [261001] 주문 표시·숨김을 위젯 애니메이션에 연결하고 Exit 완료 후 컴포넌트 숨김
* @date 2026-10-01
* [260923] 손님 테이블 도착 시 주문 정보를 델리게이트로 전달
* [260923] 착석 완료 델리게이트를 TODO 위치에서 실행
* [260923] 손님 종료 시 착석 완료 델리게이트 정리
* [260923] 주문·퇴장 이벤트에 손님 참조 전달
* [260923] 인내심 타이머의 남은 비율 계산
* @date 2026-09-23
* [261001] 주문 위젯 아이콘 직접 설정을 주문 엔트리 위젯 갱신 요청(RefreshOrderWidget)으로 변경
* @date 2026-10-01
*/

#include "MetropiaCookingCustomerCharacter.h"

#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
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
#include "Metropia/Animation/MetropiaCookingCustomerAnimInstance.h"
#include "Metropia/Components/Character/MetropiaFootstepDustComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Cooking/WorldIconWidget.h"
#include "Metropia/UI/Cooking/CustomerOrderWidget.h"
#include "Metropia/UI/Cooking/OrderInteractionController.h"

namespace MetropiaCookingCustomerAnimation
{
	// SampleModel_Skeleton용 MyAlice_ 세트. Eating 전용 애님이 없어 Interaction_Loop로 대체한다.
	const TCHAR* IdlePath = TEXT("/Game/Assets/Characters/MyAlice/Animations/MyAlice_MM_Idle.MyAlice_MM_Idle");
	const TCHAR* MovePath = TEXT("/Game/Assets/Characters/MyAlice/Animations/MyAlice_MF_Unarmed_Walk_Fwd.MyAlice_MF_Unarmed_Walk_Fwd");
	const TCHAR* EatingPath = TEXT("/Game/Assets/Characters/MyAlice/Animations/MyAlice_Interaction_Loop.MyAlice_Interaction_Loop");
}

namespace MetropiaCookingCustomerOutline
{
	// 주문 호버용 스크린 스페이스 외곽선 포스트프로세스 머터리얼.
	const TCHAR* HoverPostProcessPath = TEXT("/Game/Visual/PP_CustomerHoverOutline.PP_CustomerHoverOutline");
}

AMetropiaCookingCustomerCharacter::AMetropiaCookingCustomerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	CharacterOutline = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Character_Outline"));
	CharacterOutline->SetupAttachment(GetMesh());
	CharacterOutline->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CharacterOutline->SetGenerateOverlapEvents(false);
	CharacterOutline->SetLeaderPoseComponent(GetMesh());
	CharacterOutline->bUseBoundsFromLeaderPoseComponent = true;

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

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> HoverOutlineFinder(MetropiaCookingCustomerOutline::HoverPostProcessPath);
	if (HoverOutlineFinder.Succeeded())
	{
		HoverOutlinePostProcess = HoverOutlineFinder.Object;
	}
}

USkeletalMeshComponent* AMetropiaCookingCustomerCharacter::GetCharacterOutlineMeshComponent() const
{
	return CharacterOutline;
}

void AMetropiaCookingCustomerCharacter::PostInitProperties()
{
	Super::PostInitProperties();

	if (bEnableOccludedSilhouette)
	{
		GetMesh()->SetRenderCustomDepth(true);
		GetMesh()->SetCustomDepthStencilValue(OccludedSilhouetteStencilValue);

		CharacterOutline->SetRenderCustomDepth(true);
		CharacterOutline->SetCustomDepthStencilValue(OccludedSilhouetteStencilValue);
	}
}

void AMetropiaCookingCustomerCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 커서 호버·클릭은 Visibility 트레이스로 판정한다. BP에 저장된 충돌 응답과 무관하게 캡슐이 막도록 한다.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	if (CharacterOutline)
	{
		CharacterOutline->SetSkeletalMesh(GetMesh()->GetSkeletalMeshAsset());
		CharacterOutline->SetLeaderPoseComponent(GetMesh(), true);
	}
	
	// 블루프린트에 등록된 모자를 HatSpawnChance 확률로 머리 소켓에 붙이고 하위 아웃라인은 모자를 따라가게 한다.
	// 확률에서 탈락하면 모자와 그 하위 아웃라인 컴포넌트를 함께 제거한다.
	const bool bWearHat = FMath::FRand() < HatSpawnChance;
	const FName HatSocketName(TEXT("hat_Socket"));
	const FName CapMeshName(TEXT("Crowd_Cap"));
	TArray<USkeletalMeshComponent*> MeshComponents;
	GetComponents<USkeletalMeshComponent>(MeshComponents);
	for (USkeletalMeshComponent* MeshComponent : MeshComponents)
	{
		// 앞선 모자의 하위로 이미 제거된 컴포넌트는 건너뛴다.
		if (!IsValid(MeshComponent))
		{
			continue;
		}

		USkeletalMesh* CapMesh = MeshComponent->GetSkeletalMeshAsset();
		if (!CapMesh || CapMesh->GetFName() != CapMeshName)
		{
			continue;
		}

		const USkeletalMeshComponent* ParentMesh = Cast<USkeletalMeshComponent>(MeshComponent->GetAttachParent());
		if (ParentMesh && ParentMesh->GetSkeletalMeshAsset() == CapMesh)
		{
			continue;
		}

		if (!bWearHat)
		{
			// 하위 컴포넌트는 부모 제거 시 파괴되지 않고 상위로 재부착되므로 자식부터 지운다.
			TArray<USceneComponent*> ChildComponents;
			MeshComponent->GetChildrenComponents(true, ChildComponents);
			for (USceneComponent* ChildComponent : ChildComponents)
			{
				ChildComponent->DestroyComponent();
			}
			MeshComponent->DestroyComponent();
			continue;
		}

		if (!GetMesh()->DoesSocketExist(HatSocketName))
		{
			UE_LOG(LogTemp, Warning, TEXT("Crowd_Cap attachment failed: hat_Socket not found. Actor=%s"), *GetNameSafe(this));
			break;
		}

		MeshComponent->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, HatSocketName);
	}

	if (OrderViewerWidget)
	{
		OrderViewerWidget->InitWidget();
		if (UCustomerOrderWidget* OrderWidget = Cast<UCustomerOrderWidget>(OrderViewerWidget->GetUserWidgetObject()))
		{
			OrderWidget->SetCustomer(this);
			OrderWidget->OnOrderHidden.AddUObject(this, &ThisClass::HandleOrderWidgetHidden);
		}
		OrderViewerWidget->SetVisibility(false);
	}

	if (EmoteViewerWidget)
	{
		EmoteViewerWidget->SetVisibility(false);
	}

	// BP에 저장된 단일 노드 모드를 덮어쓰고 기존 시퀀스를 전용 블렌드 그래프에서 재생한다.
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetAnimInstanceClass(UMetropiaCookingCustomerAnimInstance::StaticClass());
	}

	RefreshAnimation();
}

void AMetropiaCookingCustomerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// AI 이동은 매 프레임 속도로 판정하고, 자세 전환은 애님 그래프에서 블렌딩한다.
	RefreshAnimation();
}

bool AMetropiaCookingCustomerCharacter::TryReceiveItem_Implementation(AActor* ItemActor)
{
	AMeropiaCookingCustomerTableActor* Table = GetAssignedTable();
	if (!HasAuthority() || !IsValid(ItemActor) || State != EMetropiaCookingCustomerState::Waiting
		|| !IsValid(Table) || Table->GetCustomer() != this)
	{
		return false;
	}

	return IMeropiaCookingItemReceiverInterface::Execute_TryReceiveItem(Table, ItemActor);
}

int32 AMetropiaCookingCustomerCharacter::GetRandomRewardCoinCount() const
{
	const int32 Min = FMath::Clamp(FMath::Min(MinCoinCount, MaxCoinCount), 0, 200);
	const int32 Max = FMath::Clamp(FMath::Max(MinCoinCount, MaxCoinCount), 0, 200);
	return FMath::RandRange(Min, Max);
}

bool AMetropiaCookingCustomerCharacter::TryServeHeldFood(AActor* Interactor)
{
	AMeropiaCookingCustomerTableActor* Table = GetAssignedTable();
	return HasAuthority() && State == EMetropiaCookingCustomerState::Waiting
		&& IsValid(Table) && Table->TryServeHeldFood(Interactor, this);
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

	if (auto* AnimInstance = Cast<UMetropiaCookingCustomerAnimInstance>(MeshComponent->GetAnimInstance()))
	{
		const bool bIsMoving = GetVelocity().SizeSquared2D() > FMath::Square(MoveAnimationSpeedThreshold);
		AnimInstance->SetAnimationState(IdleAnimation, MoveAnimation, EatingAnimation, bIsMoving, bIsEating,
			MoveAnimationBlendInSeconds, MoveAnimationBlendOutSeconds, EatingAnimationBlendSeconds);
	}
}

UOrderInteractionController* AMetropiaCookingCustomerCharacter::FindInteractionController() const
{
	return UOrderInteractionController::GetForPlayer(UGameplayStatics::GetPlayerController(this, 0));
}

void AMetropiaCookingCustomerCharacter::RegisterBodyInteraction()
{
	UOrderInteractionController* InController = FindInteractionController();
	if (InteractionController.Get() != InController)
	{
		UnregisterBodyInteraction();
		InteractionController = InController;
	}
	if (IsValid(InController))
	{
		InController->RegisterSource(this, this);
	}
}

void AMetropiaCookingCustomerCharacter::UnregisterBodyInteraction()
{
	if (InteractionController.IsValid())
	{
		InteractionController->UnregisterSource(this);
	}
	InteractionController.Reset();
	bBodyHovered = false;
	SetHoverOutline(false);
}

void AMetropiaCookingCustomerCharacter::ApplyOrderHovered(bool bHovered)
{
	SetHoverOutline(bHovered && State == EMetropiaCookingCustomerState::Waiting);
}

void AMetropiaCookingCustomerCharacter::SetHoverOutline(bool bHovered)
{
	if (bHoverOutlineActive == bHovered || !IsValid(HoverOutlinePostProcess))
	{
		return;
	}
	bHoverOutlineActive = bHovered;

	if (bHovered)
	{
		// 외곽선은 화면 후처리라 플레이어 카메라에 등록해야 그려진다. 같은 재질은 중복 등록되지 않는다.
		const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
		const AActor* ViewTarget = IsValid(PlayerController) ? PlayerController->GetViewTarget() : nullptr;
		if (UCameraComponent* Camera = IsValid(ViewTarget) ? ViewTarget->FindComponentByClass<UCameraComponent>() : nullptr)
		{
			Camera->AddOrUpdateBlendable(HoverOutlinePostProcess, 1.f);
		}
	}

	// 호버 중에는 손님 메시 전체를 호버 스텐실로 기록하고, 끝나면 평상시 실루엣 설정으로 되돌린다.
	TArray<USkeletalMeshComponent*> MeshComponents;
	GetComponents<USkeletalMeshComponent>(MeshComponents);
	for (USkeletalMeshComponent* MeshComponent : MeshComponents)
	{
		if (!IsValid(MeshComponent))
		{
			continue;
		}
		const bool bSilhouetteComponent = MeshComponent == GetMesh() || MeshComponent == CharacterOutline;
		const bool bRestoreSilhouette = bSilhouetteComponent && bEnableOccludedSilhouette;
		MeshComponent->SetRenderCustomDepth(bHovered || bRestoreSilhouette);
		MeshComponent->SetCustomDepthStencilValue(bHovered ? HoverOutlineStencilValue : OccludedSilhouetteStencilValue);
	}
}

void AMetropiaCookingCustomerCharacter::NotifyActorBeginCursorOver()
{
	Super::NotifyActorBeginCursorOver();

	if (State != EMetropiaCookingCustomerState::Waiting)
	{
		return;
	}
	RegisterBodyInteraction();
	bBodyHovered = true;
	if (InteractionController.IsValid())
	{
		InteractionController->SetSourceHovered(this, true);
	}
}

void AMetropiaCookingCustomerCharacter::NotifyActorEndCursorOver()
{
	Super::NotifyActorEndCursorOver();

	if (bBodyHovered && InteractionController.IsValid())
	{
		InteractionController->SetSourceHovered(this, false);
	}
	bBodyHovered = false;
}

void AMetropiaCookingCustomerCharacter::NotifyActorOnClicked(FKey ButtonPressed)
{
	Super::NotifyActorOnClicked(ButtonPressed);

	if (ButtonPressed != EKeys::LeftMouseButton || State != EMetropiaCookingCustomerState::Waiting)
	{
		return;
	}
	// 주문 위젯과 같은 경로로 선택 사운드와 서빙 요청을 처리한다. 실제 서빙 판정은 서버가 한다.
	RegisterBodyInteraction();
	if (InteractionController.IsValid())
	{
		InteractionController->PlaySelectSound(this);
		InteractionController->RequestServe(this);
	}
}

void AMetropiaCookingCustomerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnregisterBodyInteraction();

	if (IsValid(OrderViewerWidget))
	{
		if (UCustomerOrderWidget* OrderWidget = Cast<UCustomerOrderWidget>(OrderViewerWidget->GetUserWidgetObject()))
		{
			OrderWidget->SetCustomer(nullptr);
		}
	}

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
	
	RefreshOrderWidget();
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
		// 주문 위젯과 같은 시점에 컨트롤러에 등록해 몸체에 마우스가 닿기 전에도 카드·아이콘 호버가 몸체 외곽선에 반영되게 한다.
		if (State == EMetropiaCookingCustomerState::Waiting)
		{
			RegisterBodyInteraction();
		}
		else
		{
			UnregisterBodyInteraction();
		}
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
		if (UCustomerOrderWidget* OrderWidget = Cast<UCustomerOrderWidget>(OrderViewerWidget->GetUserWidgetObject()))
		{
			OrderWidget->HideOrder();
		}
		else
		{
			OrderViewerWidget->SetVisibility(false);
		}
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
		if (UCustomerOrderWidget* OrderWidget = Cast<UCustomerOrderWidget>(OrderViewerWidget->GetUserWidgetObject()))
		{
			OrderWidget->ShowOrder();
		}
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

void AMetropiaCookingCustomerCharacter::RefreshOrderWidget() const
{
	if (!OrderViewerWidget)
	{
		return;
	}

	// 음식·재료 아이콘 조회는 주문 위젯이 손님의 주문 정의에서 직접 한다.
	if (UCustomerOrderWidget* OrderWidget = Cast<UCustomerOrderWidget>(OrderViewerWidget->GetUserWidgetObject()))
	{
		OrderWidget->RefreshOrder();
	}
}

void AMetropiaCookingCustomerCharacter::HandleOrderWidgetHidden()
{
	if (IsValid(OrderViewerWidget))
	{
		OrderViewerWidget->SetVisibility(false);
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

	EmoteViewerWidget->InitWidget();
	UWorldIconWidget* IconWidget = Cast<UWorldIconWidget>(EmoteViewerWidget->GetUserWidgetObject());
	if (!IsValid(IconWidget))
	{
		return;
	}

	// 주문의 Exit 연출이 남아 있어도 이모트와 겹치거나 서빙 입력을 받지 않게 한다.
	if (IsValid(OrderViewerWidget))
	{
		if (UCustomerOrderWidget* OrderWidget = Cast<UCustomerOrderWidget>(OrderViewerWidget->GetUserWidgetObject()))
		{
			OrderWidget->HideOrder();
		}
		OrderViewerWidget->SetVisibility(false);
	}

	IconWidget->SetIcon(*FoundIcon);
	IconWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	EmoteViewerWidget->SetVisibility(true);
	IconWidget->PlayPopupAnimation();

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
