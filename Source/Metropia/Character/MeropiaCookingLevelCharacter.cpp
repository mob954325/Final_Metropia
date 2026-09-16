#include "MeropiaCookingLevelCharacter.h"

#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/Actor/Cooking/MeropiaCookingItemActor.h"
#include "Metropia/Actor/Item/MetropiaItemActor.h"
#include "Metropia/Components/GAS/MetropiaAbilitySetupComponent.h"
#include "Metropia/Components/Character/MetropiaRoutingRangeComponent.h"
#include "Metropia/Components/Cooking/MeropiaCookingHeldItemComponent.h"
#include "Metropia/Components/Character/MetropiaFootstepDustComponent.h"
#include "Metropia/GameInstance/MetropiaBlueprintFunctionLibrary.h"
#include "Metropia/UI/Cooking/MetropiaCookingPlayerHeldWidget.h"
#include "Metropia/UI/Cooking/WorldIconWidget.h"

AMeropiaCookingLevelCharacter::AMeropiaCookingLevelCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->bOrientRotationToMovement = true;
	}

	AbilitySystemComponent = CreateDefaultSubobject<UMetropiaAbilitySystemComponent>("AbilitySystemComponent");
	AbilitySystemComponent->SetIsReplicated(true);

	AbilitySetupComponent = CreateDefaultSubobject<UMetropiaAbilitySetupComponent>("AbilitySetupComponent");
	RoutingRangeComponent = CreateDefaultSubobject<UMetropiaRoutingRangeComponent>("RoutingRangeComponent");
	HeldItemComponent = CreateDefaultSubobject<UMeropiaCookingHeldItemComponent>("HeldItemComponent");
	FootstepDustComponent = CreateDefaultSubobject<UMetropiaFootstepDustComponent>("FootstepDustComponent");

	// 들고 있는 아이템을 보여주는 아이콘. AMetropiaCookingCustomerCharacter의
	// OrderViewerWidget과 같은 방식으로 메시에 붙인다.
	HeldItemIconWidget = CreateDefaultSubobject<UWidgetComponent>("HeldItemIconWidget");
	HeldItemIconWidget->SetupAttachment(GetMesh());
	HeldItemIconWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

UAbilitySystemComponent* AMeropiaCookingLevelCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMeropiaCookingLevelCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(AbilitySetupComponent) && IsValid(AbilitySystemComponent))
	{
		AbilitySetupComponent->InitializeCharacterAbilities(AbilitySystemComponent, this, this);
	}

	if (IsValid(HeldItemIconWidget))
	{
		HeldItemIconWidget->SetVisibility(false);
	}

	if (IsValid(HeldItemComponent))
	{
		HeldItemComponent->OnHeldItemChangedNative.AddDynamic(this, &AMeropiaCookingLevelCharacter::RefreshHeldItemIcon);

		// 이미 뭔가 들고 스폰되는 경우(리스폰 등)를 대비해 현재 상태로 한 번 맞춰둔다.
		RefreshHeldItemIcon();
	}
}

void AMeropiaCookingLevelCharacter::RefreshHeldItemIcon()
{	
	if (!IsValid(HeldItemIconWidget))
	{
		return;
	}

	if (!HeldItemComponent)
	{
		return;
	}
	
	UUserWidget* UserWidget = HeldItemIconWidget->GetUserWidgetObject();
	if (!UserWidget)
	{
		HeldItemIconWidget->InitWidget();
		UserWidget = HeldItemIconWidget->GetUserWidgetObject();
	}

	UMetropiaCookingPlayerHeldWidget* IconWidget = Cast<UMetropiaCookingPlayerHeldWidget>(UserWidget);
	if (!IconWidget)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AMeropiaCookingLevelCharacter::RefreshHeldItemIcon could not resolve a UMetropiaCookingPlayerHeldWidget. "
				"Set HeldItemIconWidget's WidgetClass to a UMetropiaCookingPlayerHeldWidget based WBP. Actor=%s"),
			*GetNameSafe(this));
		HeldItemIconWidget->SetVisibility(false);
		return;
	}
	
	const TArray<AMeropiaCookingItemActor*> items = HeldItemComponent->GetHeldAllItem();
	if (items.IsEmpty())
	{
		IconWidget->ClearAllIcons();
		return;
	}
	
	for (int itemIndex = 0; itemIndex < 3; itemIndex++)
	{
		// 아이템 없으면 비우기
		if (itemIndex >= items.Num())
		{
			IconWidget->ClearIcon(itemIndex);
			continue;
		}
		
		// 있으면 아이템 아이콘 등록
		const AMetropiaItemActor* HeldItem = Cast<AMetropiaItemActor>(items[itemIndex]);
		if (!IsValid(HeldItem) || !IsValid(HeldItem->GetItemComponent()))
		{
			HeldItemIconWidget->SetVisibility(false);
			return;
		}

		// 이미지 프래그먼트 가져오기
		const FInv_ItemManifest Manifest = HeldItem->GetItemComponent()->GetItemManifest();
		const FInv_ImageFragment* ImageFragment = UMetropiaBlueprintFunctionLibrary::FindIconFragmentOrNull(Manifest);
		if (!ImageFragment)
		{
			UE_LOG(LogTemp, Warning,
				TEXT("AMeropiaCookingLevelCharacter::RefreshHeldItemIcon found no icon fragment. Item=%s"),
				*GetNameSafe(HeldItem));
			HeldItemIconWidget->SetVisibility(false);
			return;
		}
		
		IconWidget->SetIcon(ImageFragment->GetIcon(), itemIndex);
	}
	
	HeldItemIconWidget->SetVisibility(true);
}

void AMeropiaCookingLevelCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}
