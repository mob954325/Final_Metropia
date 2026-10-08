/*
* [261006] BeginPlay에서 ViewSphere 오버랩을 갱신·조회해 초기화 시 범위 안에 있던 로컬 플레이어 반영
*          단독 컴파일 시 누락되던 SkeletalMeshComponent include 추가
* [261006] 아이콘 위젯 로컬 오프셋 설정(SetIconLocalOffset) 추가
* [261006] 로컬 오프셋을 기준점 오프셋(SetAnchorOffset)으로 변경하고 기준점 월드 위치 조회(GetAnchorWorldLocation) 추가
* @date 2026-10-06
* [261002] 범위 오버랩 활성화를 제거하고 실제 대상 선택 상태로 Activate 제어
* @date 2026-10-02
* [260730] UMetropiaEnemyInteractionIconComponent에서 적 의존부(사망 판정)를 제외한
*          아이콘 생성/표시 로직만 분리해 범용 베이스 클래스로 신규 작성.
* @date 2026-07-30
*/

#include "MetropiaInteractionIconComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionIcon.h"
#include "UObject/ConstructorHelpers.h"

// 상호작용 아이콘 진단용 로그. 기본은 꺼져 있고 콘솔에서 `Log LogMetropiaInteractionIcon Verbose`로 켠다.
DEFINE_LOG_CATEGORY_STATIC(LogMetropiaInteractionIcon, Log, All);

namespace MetropiaInteractionIconTrigger
{
	// 폰만 오버랩으로 감지하고 물리로는 막지 않는 프리셋. (DefaultEngine.ini에 등록됨)
	// Pawn 프리셋은 QueryAndPhysics + Pawn 응답 Block이라 플레이어를 튕겨내고 오버랩 이벤트도 발생하지 않는다.
	const FName CollisionProfile(TEXT("OverlapOnlyPawn"));
}

UMetropiaInteractionIconComponent::UMetropiaInteractionIconComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// 액터 BP에서 따로 지정하지 않아도 동작하도록 기본 아이콘 위젯을 물려둔다. BP에서 덮어쓸 수 있다.
	static ConstructorHelpers::FClassFinder<UMetropiaInteractionIcon> IconWidgetClassFinder(
		TEXT("/Game/Blueprints/UI/Common/Interaction/WBP_InteractionIcon")
	);

	if (IconWidgetClassFinder.Succeeded())
	{
		IconWidgetClass = IconWidgetClassFinder.Class;
	}
}

void UMetropiaInteractionIconComponent::OnRegister()
{
	Super::OnRegister();

	CreateViewSphere();
	CreateIconWidget();
}

#if WITH_EDITOR
void UMetropiaInteractionIconComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	ViewRadius = FMath::Max(0.f, ViewRadius);
	if (IsValid(ViewSphere))
	{
		ViewSphere->SetSphereRadius(ViewRadius);
	}
}
#endif

void UMetropiaInteractionIconComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!IconWidgetClass)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("UMetropiaInteractionIconComponent: IconWidgetClass가 비어 있어 상호작용 아이콘이 표시되지 않는다."));
	}

	if (IsValid(ViewSphere))
	{
		ViewSphere->OnComponentBeginOverlap.AddDynamic(this, &UMetropiaInteractionIconComponent::OnSphereBeginOverlap);
		ViewSphere->OnComponentEndOverlap.AddDynamic(this, &UMetropiaInteractionIconComponent::OnSphereEndOverlap);
	}

	SyncLocalPlayerInView();
	RefreshIcon();
}

void UMetropiaInteractionIconComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(ViewSphere))
	{
		ViewSphere->OnComponentBeginOverlap.RemoveDynamic(this, &UMetropiaInteractionIconComponent::OnSphereBeginOverlap);
		ViewSphere->OnComponentEndOverlap.RemoveDynamic(this, &UMetropiaInteractionIconComponent::OnSphereEndOverlap);
	}

	IconWidget = nullptr;

	Super::EndPlay(EndPlayReason);
}

void UMetropiaInteractionIconComponent::SetInteractionAvailable(bool bInAvailable)
{
	if (bInteractionAvailable == bInAvailable)
	{
		return;
	}

	bInteractionAvailable = bInAvailable;
	RefreshIcon();
}

void UMetropiaInteractionIconComponent::SetInteractionFocused(bool bInFocused)
{
	if (bInteractionFocused == bInFocused)
	{
		return;
	}

	bInteractionFocused = bInFocused;
	RefreshIcon();
}

void UMetropiaInteractionIconComponent::SetLooted(bool bInLooted)
{
	if (bLooted == bInLooted)
	{
		return;
	}

	bLooted = bInLooted;
	if (IsValid(IconWidget))
	{
		IconWidget->SetLooted(bLooted);
	}
}

void UMetropiaInteractionIconComponent::SetAnchorOffset(const FVector& InOffset)
{
	AnchorOffset = InOffset;
	if (IsValid(IconWidgetComponent))
	{
		IconWidgetComponent->SetRelativeLocation(AnchorOffset);
	}
}

FVector UMetropiaInteractionIconComponent::GetAnchorWorldLocation() const
{
	const USceneComponent* AttachTarget = ResolveAttachTarget();
	if (IsValid(AttachTarget))
	{
		return AttachTarget->GetComponentTransform().TransformPosition(AnchorOffset);
	}

	const AActor* Owner = GetOwner();
	return IsValid(Owner) ? Owner->GetActorLocation() : FVector::ZeroVector;
}

bool UMetropiaInteractionIconComponent::ShouldShowIcon(bool bInLocalPlayerInView, bool bInInteractionAvailable)
{
	return bInLocalPlayerInView && bInInteractionAvailable;
}

bool UMetropiaInteractionIconComponent::ShouldActivateIcon(bool bInShouldShow, bool bInInteractionFocused)
{
	return bInShouldShow && bInInteractionFocused;
}

void UMetropiaInteractionIconComponent::CreateViewSphere()
{
	if (!IsValid(ViewSphere))
	{
		ViewSphere = CreateSphere(TEXT("InteractionIconViewSphere"), ViewRadius);
	}
}

USphereComponent* UMetropiaInteractionIconComponent::CreateSphere(FName ComponentName, float InitialRadius)
{
	AActor* Owner = GetOwner();
	USceneComponent* AttachTarget = ResolveAttachTarget();
	if (!IsValid(Owner) || !IsValid(AttachTarget))
	{
		return nullptr;
	}

	USphereComponent* Sphere = NewObject<USphereComponent>(Owner, ComponentName);
	Sphere->SetupAttachment(AttachTarget);
	Sphere->SetSphereRadius(InitialRadius);
	Sphere->SetCollisionProfileName(MetropiaInteractionIconTrigger::CollisionProfile);
	Sphere->SetGenerateOverlapEvents(true);
	Sphere->RegisterComponent();

	return Sphere;
}

void UMetropiaInteractionIconComponent::CreateIconWidget()
{
	if (IsValid(IconWidgetComponent))
	{
		return;
	}

	AActor* Owner = GetOwner();
	USceneComponent* AttachTarget = ResolveAttachTarget();
	if (!IconWidgetClass || !IsValid(Owner) || !IsValid(AttachTarget))
	{
		return;
	}

	IconWidgetComponent = NewObject<UWidgetComponent>(Owner, TEXT("InteractionIconWidget"));
	IconWidgetComponent->SetupAttachment(AttachTarget);
	IconWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	IconWidgetComponent->SetWidgetClass(IconWidgetClass);
	IconWidgetComponent->SetDrawAtDesiredSize(true);
	IconWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 화면상 높이는 WBP Canvas 슬롯이 담당하므로 3D 오프셋은 주지 않는다.
	// 오프셋을 주면 부모(메시) 회전에 곱해져서 래그돌이 누울 때 옆으로 밀린다.
	// [261006] 위치는 DT 등에서 SetAnchorOffset으로 지정한 기준점 오프셋을 쓴다. 기본값은 0이다.
	IconWidgetComponent->SetRelativeLocation(AnchorOffset);
	IconWidgetComponent->RegisterComponent();

	// 위젯컴포넌트 가시성은 계속 켜둔다. 컴포넌트를 숨기면 Slate가 위젯을 tick하지 않아 애니메이션이 진행되지 않는다.
	// 표시/숨김은 아래에서 얻은 위젯의 SetVisibility로만 제어하고, 위젯은 NativeOnInitialized에서 숨김으로 시작한다.
	IconWidgetComponent->InitWidget();

	IconWidget = Cast<UMetropiaInteractionIcon>(IconWidgetComponent->GetUserWidgetObject());
	if (IsValid(IconWidget))
	{
		IconWidget->SetLooted(bLooted);
	}
}

USceneComponent* UMetropiaInteractionIconComponent::ResolveAttachTarget() const
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return nullptr;
	}

	// 캐릭터는 메시에 붙인다. 사망 시 캡슐은 죽은 자리에 남고 메시만 시체와 함께 흘러가므로,
	// 캡슐에 붙이면 트리거 범위와 아이콘이 모두 사망 지점에 고정된다.
	if (const ACharacter* OwnerCharacter = Cast<ACharacter>(Owner))
	{
		if (USkeletalMeshComponent* OwnerMesh = OwnerCharacter->GetMesh())
		{
			return OwnerMesh;
		}
	}

	return Owner->GetRootComponent();
}

void UMetropiaInteractionIconComponent::OnSphereBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	HandleSphereOverlap(OverlappedComponent, OtherActor, true);
}

void UMetropiaInteractionIconComponent::OnSphereEndOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	HandleSphereOverlap(OverlappedComponent, OtherActor, false);
}

void UMetropiaInteractionIconComponent::HandleSphereOverlap(
	const UPrimitiveComponent* Sphere, const AActor* OtherActor, bool bEntered)
{
	if (Sphere != ViewSphere || !IsLocalPlayerPawn(OtherActor) || bLocalPlayerInView == bEntered)
	{
		return;
	}

	bLocalPlayerInView = bEntered;
	RefreshIcon();
}

void UMetropiaInteractionIconComponent::SyncLocalPlayerInView()
{
	if (!IsValid(ViewSphere))
	{
		return;
	}

	// 레벨 시작 중(World BeginPlay 전)의 오버랩은 BeginOverlap 이벤트 없이 기록만 되고,
	// 액터 BeginPlay 순서에 따라 플레이어 쪽 오버랩 갱신이 아직 안 됐을 수도 있다.
	// 그래서 직접 오버랩을 갱신한 뒤 현재 목록으로 상태를 맞춘다.
	ViewSphere->UpdateOverlaps();

	TArray<AActor*> OverlappingPawns;
	ViewSphere->GetOverlappingActors(OverlappingPawns, APawn::StaticClass());

	bool bFound = false;
	for (const AActor* OverlappingPawn : OverlappingPawns)
	{
		if (IsLocalPlayerPawn(OverlappingPawn))
		{
			bFound = true;
			break;
		}
	}

	bLocalPlayerInView = bFound;
}

UMetropiaInteractionIcon* UMetropiaInteractionIconComponent::ResolveIconWidget()
{
	if (IsValid(IconWidget))
	{
		return IconWidget;
	}

	if (!IsValid(IconWidgetComponent))
	{
		return nullptr;
	}

	// OnRegister 시점에는 UWidgetComponent::InitWidget이 위젯을 만들지 못할 수 있다.
	// CreateWidget(World, ...)이 GameInstance나 PlayerController를 요구하는데 그 시점엔 아직 없을 수 있기 때문이다.
	// 그래서 생성 시 한 번만 캐싱하지 않고, 쓰는 시점에 다시 찾는다.
	IconWidgetComponent->InitWidget();
	IconWidget = Cast<UMetropiaInteractionIcon>(IconWidgetComponent->GetUserWidgetObject());

	if (IsValid(IconWidget))
	{
		IconWidget->SetLooted(bLooted);
	}

	return IconWidget;
}

void UMetropiaInteractionIconComponent::RefreshIcon()
{
	if (!ResolveIconWidget())
	{
		UE_LOG(LogMetropiaInteractionIcon, Warning,
			TEXT("[%s] 아이콘 위젯을 얻지 못해 표시를 건너뛴다. IconWidgetComponent=%s, IconWidgetClass=%s"),
			*GetNameSafe(GetOwner()),
			IsValid(IconWidgetComponent) ? TEXT("유효") : TEXT("없음"),
			IconWidgetClass ? *IconWidgetClass->GetName() : TEXT("없음"));
		return;
	}

	const bool bShouldShow = ShouldShowIcon(bLocalPlayerInView, bInteractionAvailable);
	const bool bShouldActivate = ShouldActivateIcon(bShouldShow, bInteractionFocused);

	UE_LOG(LogMetropiaInteractionIcon, Verbose,
		TEXT("[%s] InView=%d Available=%d Focused=%d -> Show=%d Activate=%d"),
		*GetNameSafe(GetOwner()),
		bLocalPlayerInView, bInteractionAvailable, bInteractionFocused, bShouldShow, bShouldActivate);

	// 표시를 먼저 반영해야 Slate가 위젯을 tick해서 Activate 재생이 진행된다. 순서를 바꾸면 안 된다.
	IconWidget->SetVisibility(bShouldShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	IconWidget->SetActivated(bShouldActivate);
}

bool UMetropiaInteractionIconComponent::IsLocalPlayerPawn(const AActor* OtherActor)
{
	const APawn* OtherPawn = Cast<APawn>(OtherActor);

	return OtherPawn && OtherPawn->IsPlayerControlled() && OtherPawn->IsLocallyControlled();
}
