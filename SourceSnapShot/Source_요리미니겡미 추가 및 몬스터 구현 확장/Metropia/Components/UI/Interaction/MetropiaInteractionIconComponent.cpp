/*
* [260730] UMetropiaEnemyInteractionIconComponent에서 적 의존부(사망 판정)를 제외한
*          아이콘 생성/표시 로직만 분리해 범용 베이스 클래스로 신규 작성.
* @date 2026-07-30
*/

#include "MetropiaInteractionIconComponent.h"

#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Metropia/Components/Character/MetropiaRoutingRangeComponent.h"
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

	CreateSpheres();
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

	if (IsValid(InteractSphere))
	{
		InteractSphere->OnComponentBeginOverlap.AddDynamic(this, &UMetropiaInteractionIconComponent::OnSphereBeginOverlap);
		InteractSphere->OnComponentEndOverlap.AddDynamic(this, &UMetropiaInteractionIconComponent::OnSphereEndOverlap);
	}

	// 이미 상호작용 가능한 상태로 스폰되거나 배치된 액터를 위해 초기값을 소유 액터에서 읽는다.
	RefreshInteractionAvailableFromOwner();

	RefreshIcon();
}

void UMetropiaInteractionIconComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (USphereComponent* Sphere : { ViewSphere.Get(), InteractSphere.Get() })
	{
		if (IsValid(Sphere))
		{
			Sphere->OnComponentBeginOverlap.RemoveDynamic(this, &UMetropiaInteractionIconComponent::OnSphereBeginOverlap);
			Sphere->OnComponentEndOverlap.RemoveDynamic(this, &UMetropiaInteractionIconComponent::OnSphereEndOverlap);
		}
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

bool UMetropiaInteractionIconComponent::ShouldShowIcon(bool bInLocalPlayerInView, bool bInInteractionAvailable)
{
	return bInLocalPlayerInView && bInInteractionAvailable;
}

bool UMetropiaInteractionIconComponent::ShouldActivateIcon(bool bInShouldShow, bool bInLocalPlayerInInteractRadius)
{
	return bInShouldShow && bInLocalPlayerInInteractRadius;
}

void UMetropiaInteractionIconComponent::CreateSpheres()
{
	if (!IsValid(ViewSphere))
	{
		ViewSphere = CreateSphere(TEXT("InteractionIconViewSphere"), ViewRadius);
	}

	if (!IsValid(InteractSphere))
	{
		// 크기는 로컬 플레이어를 처음 만날 때 그 플레이어의 RoutingRange로 정한다. 그때까지는 아무것도 겹치지 않는다.
		InteractSphere = CreateSphere(TEXT("InteractionIconInteractSphere"), 0.f);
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
	IconWidgetComponent->SetRelativeLocation(FVector::ZeroVector);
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
	if (!IsLocalPlayerPawn(OtherActor))
	{
		return;
	}

	if (Sphere == ViewSphere)
	{
		if (bLocalPlayerInView == bEntered)
		{
			return;
		}

		if (bEntered)
		{
			// 이 플레이어의 실제 F키 도달 범위를 InteractSphere 크기로 옮긴다.
			// SetSphereRadius가 오버랩을 재계산하므로, 이미 그 안에 서 있으면 곧바로 BeginOverlap이 발생한다.
			ResizeInteractSphereFor(OtherActor);

			// 푸시를 놓칠 수 있는 파생 클래스를 위해 여기서 상호작용 가능 여부를 다시 읽는다.
			RefreshInteractionAvailableFromOwner();
		}

		bLocalPlayerInView = bEntered;
	}
	else if (Sphere == InteractSphere)
	{
		if (bLocalPlayerInInteractRadius == bEntered)
		{
			return;
		}

		bLocalPlayerInInteractRadius = bEntered;
	}
	else
	{
		return;
	}

	RefreshIcon();
}

void UMetropiaInteractionIconComponent::ResizeInteractSphereFor(const AActor* PlayerActor)
{
	if (!IsValid(InteractSphere) || !IsValid(PlayerActor))
	{
		return;
	}

	const UMetropiaRoutingRangeComponent* RoutingRangeComponent =
		PlayerActor->FindComponentByClass<UMetropiaRoutingRangeComponent>();
	if (!RoutingRangeComponent)
	{
		UE_LOG(LogTemp, Error,
			TEXT("UMetropiaInteractionIconComponent: 플레이어에 UMetropiaRoutingRangeComponent가 없어 활성 범위를 알 수 없다."));
		return;
	}

	const float RoutingRange = RoutingRangeComponent->GetRoutingRange();
	if (RoutingRange > ViewRadius)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("UMetropiaInteractionIconComponent: ViewRadius(%.0f)가 플레이어 RoutingRange(%.0f)보다 작다. ViewRadius를 더 크게 잡을 것."),
			ViewRadius, RoutingRange);
	}

	InteractSphere->SetSphereRadius(FMath::Min(RoutingRange, ViewRadius));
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
	const bool bShouldActivate = ShouldActivateIcon(bShouldShow, bLocalPlayerInInteractRadius);

	UE_LOG(LogMetropiaInteractionIcon, Verbose,
		TEXT("[%s] InView=%d Available=%d InInteract=%d -> Show=%d Activate=%d"),
		*GetNameSafe(GetOwner()),
		bLocalPlayerInView, bInteractionAvailable, bLocalPlayerInInteractRadius, bShouldShow, bShouldActivate);

	// 표시를 먼저 반영해야 Slate가 위젯을 tick해서 Activate 재생이 진행된다. 순서를 바꾸면 안 된다.
	IconWidget->SetVisibility(bShouldShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	IconWidget->SetActivated(bShouldActivate);
}

bool UMetropiaInteractionIconComponent::IsLocalPlayerPawn(const AActor* OtherActor)
{
	const APawn* OtherPawn = Cast<APawn>(OtherActor);

	return OtherPawn && OtherPawn->IsPlayerControlled() && OtherPawn->IsLocallyControlled();
}
