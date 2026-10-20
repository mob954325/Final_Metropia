#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

// 샷건(GA_ShotgunRangedAttack, wp_003) 좌클릭이 "눌렀는데 아무 일도 안 일어나는" 경로를 재현한다.
// 실제 사격(TargetData/몽타주)까지는 돌리지 않고, 입력이 어떤 어빌리티를 고르는지와
// 활성 상태가 남는지만 본다. 선택 로직은 UMetropiaAbilitySystemComponent::InputTagPressed 와 같다.

#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Metropia/AbilitySystem/MetropiaAbilitySystemComponent.h"
#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Player/MetropiaPlayerController.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "UObject/UnrealType.h"

namespace MetropiaShotgunActivationTests
{
constexpr const TCHAR* ShotgunAbilityPath = TEXT("/Game/Blueprints/AbilitySystem/Metropia/Abilities/Projectile/GA_ShotgunRangedAttack.GA_ShotgunRangedAttack_C");
constexpr const TCHAR* SpreadAbilityPath = TEXT("/Game/Blueprints/AbilitySystem/Metropia/Abilities/Projectile/GA_SpreadRangedAttack.GA_SpreadRangedAttack_C");
constexpr const TCHAR* AimAbilityPath = TEXT("/Game/Blueprints/AbilitySystem/Metropia/Abilities/Projectile/GA_RangedAim.GA_RangedAim_C");
constexpr const TCHAR* ReloadAbilityPath = TEXT("/Game/Blueprints/AbilitySystem/Metropia/Abilities/Projectile/GA_ReloadAbility.GA_ReloadAbility_C");
constexpr const TCHAR* GrenadeAbilityPath = TEXT("/Game/Blueprints/Skills/GA_ByoriGrenade.GA_ByoriGrenade_C");
constexpr const TCHAR* PlayerCharacterBlueprintPath = TEXT("/Game/Blueprints/Character/BP_MannequinCharacter.BP_MannequinCharacter_C");
const FName ShotgunItemId(TEXT("wp_003"));
const FName OtherGunItemId(TEXT("wp_002"));

void SetIntProperty(UScriptStruct* Struct, void* Container, const TCHAR* Name, int32 Value)
{
	FindFProperty<FIntProperty>(Struct, Name)->SetPropertyValue_InContainer(Container, Value);
}

struct FFixture
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	UWorld* World = nullptr;
	AMetropiaPlayerController* Controller = nullptr;
	AMetropiaCharacter* Player = nullptr;
	UMetropiaAbilitySystemComponent* ASC = nullptr;
	UInv_InventoryComponent* Inventory = nullptr;
	TSubclassOf<UGameplayAbility> ShotgunClass;
	TSubclassOf<UGameplayAbility> SpreadClass;
	TSubclassOf<UGameplayAbility> AimClass;
	TSubclassOf<UGameplayAbility> ReloadClass;
	TSubclassOf<UGameplayAbility> GrenadeClass;
	int32 ActivationCount = 0;
	FGameplayTag LMB;
	FGameplayTag RMB;

	// bRealCharacter: 몽타주/애님 BP가 붙은 실제 플레이어 BP를 쓰고 수류탄·재장전 어빌리티도 부여한다.
	// false면 몽타주가 없는 순수 C++ 캐릭터라 사격이 시작되자마자 끝난다.
	explicit FFixture(bool bRealCharacter = false)
	{
		GameInstance->InitializeStandalone();
		World = GameInstance->GetWorld();
		if (bRealCharacter)
		{
			// 실제 게임처럼 월드가 BeginPlay를 한 상태에서 액터를 만든다. 시작하지 않은 월드에서는
			// 애님 인스턴스의 몽타주 종료 델리게이트가 나가지 않아 어빌리티가 끝나지 않는다.
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
		}
		Controller = World->SpawnActor<AMetropiaPlayerController>();
		ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
		LocalPlayer->PlayerController = Controller;
		Controller->Player = LocalPlayer;
		World->AddController(Controller);
		if (bRealCharacter)
		{
			// 월드를 틱하면 컨트롤러가 입력 컴포넌트를 만들며 SetupInputComponent를 부르는데, C++ 기본 컨트롤러에는
			// BP에서 지정하는 InputConfig가 없어 assert가 난다. 이 테스트는 입력을 ASC로 직접 넣으므로 컨트롤러 틱은 필요 없다.
			Controller->SetActorTickEnabled(false);
		}

		UClass* CharacterClass = AMetropiaCharacter::StaticClass();
		if (bRealCharacter)
		{
			CharacterClass = LoadClass<AMetropiaCharacter>(nullptr, PlayerCharacterBlueprintPath);
		}
		if (!CharacterClass)
		{
			return;
		}
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Player = World->SpawnActor<AMetropiaCharacter>(CharacterClass, FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator, SpawnParams);
		if (!Player)
		{
			return;
		}

		ASC = Cast<UMetropiaAbilitySystemComponent>(Player->GetAbilitySystemComponent());
		Inventory = Controller->GetPlayerInventoryComponent();
		if (!ASC || !Inventory)
		{
			return;
		}

		ASC->InitAbilityActorInfo(Player, Player);
		// 실제 게임에서는 Possess 때 채워진다. 어빌리티가 인벤토리를 찾는 경로(ActorInfo->PlayerController)만 맞춘다.
		ASC->AbilityActorInfo->PlayerController = Controller;

		// 탄약이 다 떨어진 특수무기를 기본 무기로 바꾸는 경로(EquipBaseWeapon)는 이 테스트의 관심사가 아니다.
		FindFProperty<FBoolProperty>(UInv_InventoryComponent::StaticClass(), TEXT("bAutoSwitchToBaseWeaponWhenOutOfAmmo"))
			->SetPropertyValue_InContainer(Inventory, false);

		ShotgunClass = LoadClass<UGameplayAbility>(nullptr, ShotgunAbilityPath);
		SpreadClass = LoadClass<UGameplayAbility>(nullptr, SpreadAbilityPath);
		AimClass = LoadClass<UGameplayAbility>(nullptr, AimAbilityPath);
		LMB = FMetropiaGameplayTags::Get().InputTag_LMB;
		RMB = FMetropiaGameplayTags::Get().InputTag_RMB;
		if (ShotgunClass && SpreadClass && AimClass)
		{
			ASC->AddCharacterAbilities({ShotgunClass, SpreadClass, AimClass});
		}
		if (bRealCharacter)
		{
			ReloadClass = LoadClass<UGameplayAbility>(nullptr, ReloadAbilityPath);
			GrenadeClass = LoadClass<UGameplayAbility>(nullptr, GrenadeAbilityPath);
			if (ReloadClass && GrenadeClass)
			{
				ASC->AddCharacterAbilities({ReloadClass, GrenadeClass});
			}
		}
		ASC->AbilityActivatedCallbacks.AddLambda([this](UGameplayAbility*) { ++ActivationCount; });
	}

	~FFixture()
	{
		GameInstance->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	bool IsReady() const { return Player && ASC && Inventory && ShotgunClass && SpreadClass && AimClass && LMB.IsValid() && RMB.IsValid(); }

	FGameplayAbilitySpec* AimSpec() const { return ASC->FindAbilitySpecFromClass(AimClass); }
	bool IsAiming() const { return ASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_Aiming); }

	// 장착 원거리 무기를 인벤토리에 만든다. 탄창/예비는 인자로 정한다. MaxTotal 0 = 예비 무한(기본 권총 방식).
	UInv_InventoryItem* AddWeapon(FName ItemId, int32 Loaded, int32 MaxTotal, int32 Reserve, bool bEquipped = true)
	{
		FInv_ItemManifest Manifest;
		*FindFProperty<FStructProperty>(FInv_ItemManifest::StaticStruct(), TEXT("ItemType"))
			->ContainerPtrToValuePtr<FGameplayTag>(&Manifest) = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Equipment.Weapons.Axe"));

		FInv_ItemIdentityFragment Identity;
		FindFProperty<FNameProperty>(FInv_ItemIdentityFragment::StaticStruct(), TEXT("ItemId"))
			->SetPropertyValue_InContainer(&Identity, ItemId);
		Manifest.GetFragmentsMutable().Add(TInstancedStruct<FInv_ItemFragment>::Make<FInv_ItemIdentityFragment>(Identity));

		FInv_WeaponAmmoFragment Ammo;
		*FindFProperty<FStructProperty>(FInv_WeaponAmmoFragment::StaticStruct(), TEXT("AmmoItemType"))
			->ContainerPtrToValuePtr<FGameplayTag>(&Ammo) = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Ammunition.Bullet.Normal"));
		SetIntProperty(FInv_WeaponAmmoFragment::StaticStruct(), &Ammo, TEXT("MagazineSize"), 8);
		SetIntProperty(FInv_WeaponAmmoFragment::StaticStruct(), &Ammo, TEXT("LoadedAmmoCount"), Loaded);
		SetIntProperty(FInv_WeaponAmmoFragment::StaticStruct(), &Ammo, TEXT("MaxTotalAmmo"), MaxTotal);
		SetIntProperty(FInv_WeaponAmmoFragment::StaticStruct(), &Ammo, TEXT("ReserveAmmoCount"), Reserve);
		FindFProperty<FBoolProperty>(FInv_WeaponAmmoFragment::StaticStruct(), TEXT("bInitialAmmoApplied"))
			->SetPropertyValue_InContainer(&Ammo, true);
		Manifest.GetFragmentsMutable().Add(TInstancedStruct<FInv_ItemFragment>::Make<FInv_WeaponAmmoFragment>(Ammo));

		// FInv_EquipmentFragment는 플러그인에서 export되지 않아 직접 생성하면 링크가 안 된다. 리플렉션으로 만든다.
		TInstancedStruct<FInv_ItemFragment> EquipmentFragment;
		EquipmentFragment.InitializeAsScriptStruct(FInv_EquipmentFragment::StaticStruct());
		Manifest.GetFragmentsMutable().Add(EquipmentFragment);

		AActor* Pickup = World->SpawnActor<AActor>();
		UInv_ItemComponent* ItemComponent = NewObject<UInv_ItemComponent>(Pickup);
		Pickup->AddInstanceComponent(ItemComponent);
		ItemComponent->RegisterComponent();
		ItemComponent->InitItemManifest(Manifest);
		Inventory->Server_AddNewItem_Implementation(ItemComponent, 0, 0);

		const TArray<UInv_InventoryItem*> Items = Inventory->GetAllItems();
		UInv_InventoryItem* Item = Items.IsEmpty() ? nullptr : Items.Last();
		if (IsValid(Item))
		{
			if (FInv_EquipmentFragment* Equip = Item->GetItemManifestMutable().GetFragmentOfTypeMutable<FInv_EquipmentFragment>())
			{
				Equip->bEquipped = bEquipped;
			}
		}
		return Item;
	}

	// 수류탄 스택을 인벤토리에 넣는다 (Q 어빌리티의 CanActivate가 이 아이템을 요구한다).
	void AddGrenades(int32 Count)
	{
		FInv_ItemManifest Manifest;
		*FindFProperty<FStructProperty>(FInv_ItemManifest::StaticStruct(), TEXT("ItemType"))
			->ContainerPtrToValuePtr<FGameplayTag>(&Manifest) = FGameplayTag::RequestGameplayTag(TEXT("GameItems.Consumables.Grenade"));
		FInv_StackableFragment Stack;
		Stack.SetStackCount(Count);
		SetIntProperty(FInv_StackableFragment::StaticStruct(), &Stack, TEXT("MaxStackSize"), Count);
		Manifest.GetFragmentsMutable().Add(TInstancedStruct<FInv_ItemFragment>::Make<FInv_StackableFragment>(Stack));

		AActor* Pickup = World->SpawnActor<AActor>();
		UInv_ItemComponent* ItemComponent = NewObject<UInv_ItemComponent>(Pickup);
		Pickup->AddInstanceComponent(ItemComponent);
		ItemComponent->RegisterComponent();
		ItemComponent->InitItemManifest(Manifest);
		Inventory->Server_AddNewItem_Implementation(ItemComponent, Count, 0);
	}

	// 월드를 Seconds만큼 30fps로 틱한다. 매 프레임 직전에 Each를 부른다(입력 유지 등).
	void Step(float Seconds, TFunctionRef<void()> Each)
	{
		const float DeltaTime = 1.f / 30.f;
		const int32 Frames = FMath::Max(1, FMath::CeilToInt(Seconds / DeltaTime));
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			Each();
			World->Tick(LEVELTICK_All, DeltaTime);
			// 시작하지 않은 테스트 월드에서는 메시 애님이 월드 틱으로 진행되지 않아 몽타주가 0초에 멈춘다.
			// 몽타주 진행과 노티파이 발생을 위해 애님을 직접 틱한다.
			if (USkeletalMeshComponent* Mesh = Player ? Player->GetMesh() : nullptr)
			{
				if (Mesh->GetAnimInstance())
				{
					Mesh->TickAnimation(DeltaTime, false);
					// 몽타주 종료/블렌드아웃 이벤트와 노티파이는 포즈 평가 이후에 내보내진다.
					Mesh->RefreshBoneTransforms();
				}
			}
		}
	}

	bool IsMontagePlaying() const
	{
		const UAnimInstance* AnimInstance = Player && Player->GetMesh() ? Player->GetMesh()->GetAnimInstance() : nullptr;
		return AnimInstance && AnimInstance->IsAnyMontagePlaying();
	}

	FString StateString() const
	{
		const FMetropiaGameplayTags& Tags = FMetropiaGameplayTags::Get();
		const FGameplayAbilitySpec* Grenade = GrenadeClass ? ASC->FindAbilitySpecFromClass(GrenadeClass) : nullptr;
		const UAnimInstance* AnimInstance = Player && Player->GetMesh() ? Player->GetMesh()->GetAnimInstance() : nullptr;
		const UAnimMontage* Montage = AnimInstance ? AnimInstance->GetCurrentActiveMontage() : nullptr;
		const float MontagePosition = (AnimInstance && Montage) ? AnimInstance->Montage_GetPosition(Montage) : -1.f;
		return FString::Printf(TEXT("shotgunActive=%d grenadeActive=%d aiming=%d skillCasting=%d reloading=%d rolling=%d montage=%s pos=%.3f/%.3f activations=%d worldTime=%.2f begunPlay=%d animInstance=%d"),
			ShotgunSpec() && ShotgunSpec()->IsActive(), Grenade && Grenade->IsActive(), IsAiming(),
			ASC->HasMatchingGameplayTag(Tags.State_SkillCasting), ASC->HasMatchingGameplayTag(Tags.State_Reloading),
			ASC->HasMatchingGameplayTag(Tags.State_Rolling), *GetNameSafe(Montage), MontagePosition,
			Montage ? Montage->GetPlayLength() : 0.f, ActivationCount, World->GetTimeSeconds(), World->HasBegunPlay(), AnimInstance != nullptr);
	}

	void SetLoadedAmmo(UInv_InventoryItem* Weapon, int32 Loaded)
	{
		FInv_WeaponAmmoFragment* Ammo = Weapon->GetItemManifestMutable().GetFragmentOfTypeMutable<FInv_WeaponAmmoFragment>();
		SetIntProperty(FInv_WeaponAmmoFragment::StaticStruct(), Ammo, TEXT("LoadedAmmoCount"), Loaded);
	}

	FGameplayAbilitySpec* ShotgunSpec() const { return ASC->FindAbilitySpecFromClass(ShotgunClass); }
	FGameplayAbilitySpec* SpreadSpec() const { return ASC->FindAbilitySpecFromClass(SpreadClass); }

	// 좌클릭이 선택할 어빌리티. InputTagPressed가 쓰는 것과 같은 FindActivatableInputAbilitySpec 경유다.
	// 이미 활성 중인 LMB 스펙이 있으면 InputTagPressed는 그쪽을 먼저 고르므로 그 경우는 별도 테스트에서 본다.
	FGameplayAbilitySpecHandle SelectedForLMB() const
	{
		FGameplayAbilitySpecHandle Handle;
		ASC->FindActivatableAbilityHandleByInputTag(LMB, Handle);
		return Handle;
	}
};
}

// 대조군: 정상 상태(wp_003 장착 + 탄 있음)에서는 샷건이 선택돼야 한다. 이게 깨지면 나머지 결과는 믿을 수 없다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunBaselineTest,
	"Metropia.Shotgun.Activation.BaselineSelectsShotgun",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunBaselineTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaShotgunActivationTests;
	FFixture Fixture;
	if (!TestTrue(TEXT("Fixture ready (player, ASC, inventory, GA classes)"), Fixture.IsReady()))
	{
		return false;
	}
	if (!TestNotNull(TEXT("Shotgun item created"), Fixture.AddWeapon(ShotgunItemId, 8, 32, 24)))
	{
		return false;
	}
	TestTrue(TEXT("Equipped ranged weapon is visible to abilities"), IsValid(Fixture.Inventory->GetEquippedRangedWeapon()));
	TestTrue(TEXT("Loaded ammo is visible to abilities"), Fixture.Inventory->HasLoadedAmmoInEquippedWeapon());
	TestTrue(TEXT("Shotgun ability granted"), Fixture.ShotgunSpec() != nullptr);
	TestTrue(TEXT("LMB selects the shotgun ability (priority 150 over Spread 100)"),
		Fixture.ShotgunSpec() && Fixture.SelectedForLMB() == Fixture.ShotgunSpec()->Handle);
	return true;
}

// 장착 무기가 없으면 어떤 원거리 어빌리티도 고를 수 없다 (HasEquippedRangedWeapon).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunNoWeaponTest,
	"Metropia.Shotgun.Activation.NoEquippedWeaponSelectsNothing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunNoWeaponTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaShotgunActivationTests;
	FFixture Fixture;
	if (!TestTrue(TEXT("Fixture ready"), Fixture.IsReady()))
	{
		return false;
	}
	Fixture.AddWeapon(ShotgunItemId, 8, 32, 24, /*bEquipped=*/false);
	TestFalse(TEXT("Carried but unequipped weapon is not an equipped ranged weapon"), IsValid(Fixture.Inventory->GetEquippedRangedWeapon()));
	TestFalse(TEXT("Nothing is selected for LMB without an equipped weapon"), Fixture.SelectedForLMB().IsValid());
	return true;
}

// RequiredWeaponItemId(wp_003)와 다른 무기를 들면 샷건 대신 Spread가 선택된다.
// 장착 무기의 ItemId가 wp_003이 아닌데 샷건 모션이 기대되는 상황이면 여기가 원인이다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunWrongWeaponTest,
	"Metropia.Shotgun.Activation.OtherWeaponFallsBackToSpread",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunWrongWeaponTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaShotgunActivationTests;
	FFixture Fixture;
	if (!TestTrue(TEXT("Fixture ready"), Fixture.IsReady()))
	{
		return false;
	}
	Fixture.AddWeapon(OtherGunItemId, 8, 32, 24);
	const FGameplayAbilitySpecHandle Selected = Fixture.SelectedForLMB();
	TestTrue(TEXT("Spread ability is selected for a non-wp_003 weapon"),
		Fixture.SpreadSpec() && Selected == Fixture.SpreadSpec()->Handle);
	TestFalse(TEXT("Shotgun ability is not selected for a non-wp_003 weapon"),
		Fixture.ShotgunSpec() && Selected == Fixture.ShotgunSpec()->Handle);
	return true;
}

// 차단 태그가 하나라도 남아 있으면 샷건도, 대체 어빌리티(Spread)도 못 고른다. 태그가 풀리면 다시 고른다.
// 재장전/스킬/구르기가 비정상 종료되어 태그가 남는 상황이 곧 "클릭해도 공격이 안 나감"이 된다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunBlockedTagsTest,
	"Metropia.Shotgun.Activation.StateTagsBlockLmb",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunBlockedTagsTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaShotgunActivationTests;
	FFixture Fixture;
	if (!TestTrue(TEXT("Fixture ready"), Fixture.IsReady()))
	{
		return false;
	}
	Fixture.AddWeapon(ShotgunItemId, 8, 32, 24);
	const FMetropiaGameplayTags& Tags = FMetropiaGameplayTags::Get();
	const TArray<TPair<const TCHAR*, FGameplayTag>> BlockingTags = {
		{TEXT("State.Reloading"), Tags.State_Reloading},
		{TEXT("State.SkillCasting"), Tags.State_SkillCasting},
		{TEXT("State.SkillTargeting"), Tags.State_SkillTargeting},
		{TEXT("State.Rolling"), Tags.State_Rolling},
	};

	for (const TPair<const TCHAR*, FGameplayTag>& Entry : BlockingTags)
	{
		Fixture.ASC->AddLooseGameplayTag(Entry.Value);
		TestFalse(FString::Printf(TEXT("%s present: LMB selects nothing"), Entry.Key), Fixture.SelectedForLMB().IsValid());
		Fixture.ASC->RemoveLooseGameplayTag(Entry.Value);
		TestTrue(FString::Printf(TEXT("%s cleared: LMB selects the shotgun again"), Entry.Key),
			Fixture.ShotgunSpec() && Fixture.SelectedForLMB() == Fixture.ShotgunSpec()->Handle);
	}
	return true;
}

// 탄창이 비고 예비도 없으면 공탄 경로로 들어가 입력을 뗄 때까지 어빌리티가 유지된다(대조군: 떼면 끝난다).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunDryFireReleaseTest,
	"Metropia.Shotgun.Activation.DryFireEndsOnRelease",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunDryFireReleaseTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaShotgunActivationTests;
	FFixture Fixture;
	if (!TestTrue(TEXT("Fixture ready"), Fixture.IsReady()))
	{
		return false;
	}
	Fixture.AddWeapon(ShotgunItemId, /*Loaded=*/0, /*MaxTotal=*/32, /*Reserve=*/0);

	Fixture.ASC->InputTagPressed(Fixture.LMB);
	TestTrue(TEXT("Dry-fire press activates the shotgun ability"), Fixture.ShotgunSpec() && Fixture.ShotgunSpec()->IsActive());

	Fixture.ASC->InputTagReleased(Fixture.LMB);
	TestFalse(TEXT("Releasing LMB ends the dry-fire ability"), Fixture.ShotgunSpec() && Fixture.ShotgunSpec()->IsActive());
	return true;
}

// 공탄 상태에서 입력 해제가 전달되지 않으면(예: 인벤토리 UI가 입력을 가로챔) LMB 스펙이 활성으로 남는다.
// InputTagPressed는 활성 LMB 스펙을 먼저 고르므로, 이후 탄을 채워도 새 클릭이 사격으로 이어지지 않는다.
// 기대 동작: 탄이 생긴 뒤의 새 클릭은 새 활성화로 이어져야 한다. 지금 코드에서는 실패해야 재현된 것이다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunMissedReleaseTest,
	"Metropia.Shotgun.Activation.MissedReleaseDoesNotSwallowNextClick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunMissedReleaseTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaShotgunActivationTests;
	FFixture Fixture;
	if (!TestTrue(TEXT("Fixture ready"), Fixture.IsReady()))
	{
		return false;
	}
	UInv_InventoryItem* Weapon = Fixture.AddWeapon(ShotgunItemId, /*Loaded=*/0, /*MaxTotal=*/32, /*Reserve=*/0);
	if (!TestNotNull(TEXT("Shotgun item created"), Weapon))
	{
		return false;
	}

	Fixture.ASC->InputTagPressed(Fixture.LMB);
	if (!TestTrue(TEXT("Precondition: dry-fire left the shotgun ability active"), Fixture.ShotgunSpec() && Fixture.ShotgunSpec()->IsActive()))
	{
		return false;
	}
	const int32 ActivationsBefore = Fixture.ActivationCount;

	// 입력 해제 없이 탄이 생긴 상황(재장전 완료 등).
	Fixture.SetLoadedAmmo(Weapon, 8);
	TestTrue(TEXT("Ammo is available again"), Fixture.Inventory->HasLoadedAmmoInEquippedWeapon());

	Fixture.ASC->InputTagPressed(Fixture.LMB);
	TestTrue(TEXT("The next click starts a new activation instead of being swallowed by the stale dry-fire spec"),
		Fixture.ActivationCount > ActivationsBefore);
	return true;
}

// ---- 조준(RMB) 이후 사격 ----------------------------------------------------------------------
// 테스트 월드에는 몽타주가 없어서, 사격이 시작되면 OnTargetDataReady가 "몽타주 없음"으로 곧바로 끝낸다.
// 그래서 "LMB를 누르면 활성화가 한 번 일어난다(ActivationCount 증가)"를 "사격이 시작됐다"의 대리 지표로 쓴다.

// 대조군: 탄이 있는 정상 상태에서 LMB 한 번이 활성화로 이어지고, 어빌리티가 남지 않는다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunClickActivatesTest,
	"Metropia.Shotgun.Aim.ClickActivatesAndLeavesNothingActive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunClickActivatesTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaShotgunActivationTests;
	FFixture Fixture;
	if (!TestTrue(TEXT("Fixture ready"), Fixture.IsReady()))
	{
		return false;
	}
	Fixture.AddWeapon(ShotgunItemId, 8, 32, 24);

	Fixture.ASC->InputTagPressed(Fixture.LMB);
	Fixture.ASC->InputTagReleased(Fixture.LMB);
	TestEqual(TEXT("One click activates one ability"), Fixture.ActivationCount, 1);
	TestFalse(TEXT("Shotgun ability is not left active after the (montage-less) fire path"),
		Fixture.ShotgunSpec() && Fixture.ShotgunSpec()->IsActive());
	return true;
}

// 조준을 켠 채로(RMB 누름) 사격할 수 있어야 하고, 조준 상태가 유지돼야 한다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunFireWhileAimingTest,
	"Metropia.Shotgun.Aim.FiresWhileAimHeld",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunFireWhileAimingTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaShotgunActivationTests;
	FFixture Fixture;
	if (!TestTrue(TEXT("Fixture ready"), Fixture.IsReady()))
	{
		return false;
	}
	Fixture.AddWeapon(ShotgunItemId, 8, 32, 24);

	Fixture.ASC->InputTagPressed(Fixture.RMB);
	Fixture.ASC->InputTagHeld(Fixture.RMB);
	TestTrue(TEXT("Aim ability is active"), Fixture.AimSpec() && Fixture.AimSpec()->IsActive());
	TestTrue(TEXT("State.Aiming is present"), Fixture.IsAiming());
	TestTrue(TEXT("Character reports ranged aiming"), Fixture.Player->IsRangedAiming());

	const int32 Before = Fixture.ActivationCount;
	Fixture.ASC->InputTagPressed(Fixture.LMB);
	Fixture.ASC->InputTagHeld(Fixture.LMB);
	Fixture.ASC->InputTagReleased(Fixture.LMB);
	TestTrue(TEXT("LMB while aiming activates the shotgun"), Fixture.ActivationCount > Before);
	TestTrue(TEXT("Aiming survives the shot"), Fixture.IsAiming());

	Fixture.ASC->InputTagReleased(Fixture.RMB);
	TestFalse(TEXT("Releasing RMB ends aiming"), Fixture.IsAiming());
	TestFalse(TEXT("Character stops ranged aiming"), Fixture.Player->IsRangedAiming());

	const int32 BeforeAfterAim = Fixture.ActivationCount;
	Fixture.ASC->InputTagPressed(Fixture.LMB);
	Fixture.ASC->InputTagReleased(Fixture.LMB);
	TestTrue(TEXT("LMB after aiming ended activates the shotgun"), Fixture.ActivationCount > BeforeAfterAim);
	return true;
}

// 조준(RMB)·사격(LMB)·유지(Tick)·구르기 태그를 가능한 모든 순서(최대 6단계)로 눌러 본 뒤,
// 모든 입력을 뗀 상태에서 LMB가 막혀 있는 순서를 찾는다. 막힘의 기준은 두 가지다.
//   1) 입력을 다 뗐는데 LMB 어빌리티(샷건/Spread)가 활성으로 남아 있다.
//   2) 그 상태에서 LMB를 한 번 눌러도 활성화가 일어나지 않는다.
// 탄은 끝까지 남아 있고(탄창 8), 차단 태그는 이 시퀀스가 직접 넣은 Rolling만 쓴다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunAimSequenceSearchTest,
	"Metropia.Shotgun.Aim.NoInputOrderLeavesLmbBlocked",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunAimSequenceSearchTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaShotgunActivationTests;
	FFixture Fixture;
	if (!TestTrue(TEXT("Fixture ready"), Fixture.IsReady()))
	{
		return false;
	}
	Fixture.AddWeapon(ShotgunItemId, 8, 32, 24);
	const FGameplayTag RollingTag = FMetropiaGameplayTags::Get().State_Rolling;

	// 수천 번의 입력에서 어빌리티가 찍는 Warning 로그를 끈다. 끝나면 되돌린다.
	struct FQuietLog
	{
		ELogVerbosity::Type Saved = LogGameplayTags.GetVerbosity();
		FQuietLog() { LogGameplayTags.SetVerbosity(ELogVerbosity::Error); }
		~FQuietLog() { LogGameplayTags.SetVerbosity(Saved); }
	} QuietLog;

	enum EStep : int32 { ToggleLMB, ToggleRMB, Tick, ToggleRoll, StepCount };
	constexpr int32 MaxLength = 6;

	TArray<FString> Violations;
	int32 SequencesRun = 0;

	for (int32 Length = 1; Length <= MaxLength; ++Length)
	{
		int32 Total = 1;
		for (int32 i = 0; i < Length; ++i)
		{
			Total *= StepCount;
		}

		for (int32 Code = 0; Code < Total; ++Code)
		{
			bool bLeftDown = false;
			bool bRightDown = false;
			bool bRolling = false;
			FString Description;

			int32 Remaining = Code;
			for (int32 i = 0; i < Length; ++i)
			{
				const int32 Step = Remaining % StepCount;
				Remaining /= StepCount;
				switch (Step)
				{
				case ToggleLMB:
					Description += bLeftDown ? TEXT("L- ") : TEXT("L+ ");
					if (!bLeftDown)
					{
						Fixture.ASC->InputTagPressed(Fixture.LMB);
						Fixture.ASC->InputTagHeld(Fixture.LMB);
					}
					else
					{
						Fixture.ASC->InputTagReleased(Fixture.LMB);
					}
					bLeftDown = !bLeftDown;
					break;
				case ToggleRMB:
					Description += bRightDown ? TEXT("R- ") : TEXT("R+ ");
					if (!bRightDown)
					{
						Fixture.ASC->InputTagPressed(Fixture.RMB);
						Fixture.ASC->InputTagHeld(Fixture.RMB);
					}
					else
					{
						Fixture.ASC->InputTagReleased(Fixture.RMB);
					}
					bRightDown = !bRightDown;
					break;
				case Tick:
					Description += TEXT("Tick ");
					if (bLeftDown)
					{
						Fixture.ASC->InputTagHeld(Fixture.LMB);
					}
					if (bRightDown)
					{
						Fixture.ASC->InputTagHeld(Fixture.RMB);
					}
					break;
				case ToggleRoll:
					Description += bRolling ? TEXT("Roll- ") : TEXT("Roll+ ");
					if (bRolling)
					{
						Fixture.ASC->RemoveLooseGameplayTag(RollingTag);
					}
					else
					{
						Fixture.ASC->AddLooseGameplayTag(RollingTag);
					}
					bRolling = !bRolling;
					break;
				}
			}

			// 모든 입력을 뗀다. 구르기도 끝낸다.
			if (bLeftDown)
			{
				Fixture.ASC->InputTagReleased(Fixture.LMB);
			}
			if (bRightDown)
			{
				Fixture.ASC->InputTagReleased(Fixture.RMB);
			}
			if (bRolling)
			{
				Fixture.ASC->RemoveLooseGameplayTag(RollingTag);
			}

			const bool bShotgunActive = Fixture.ShotgunSpec() && Fixture.ShotgunSpec()->IsActive();
			const bool bSpreadActive = Fixture.SpreadSpec() && Fixture.SpreadSpec()->IsActive();
			if (bShotgunActive || bSpreadActive)
			{
				Violations.Add(FString::Printf(TEXT("[%s] LMB ability left active after all inputs released (shotgun=%d spread=%d aiming=%d)"),
					*Description.TrimEnd(), bShotgunActive, bSpreadActive, Fixture.IsAiming()));
			}
			else
			{
				const int32 Before = Fixture.ActivationCount;
				Fixture.ASC->InputTagPressed(Fixture.LMB);
				Fixture.ASC->InputTagReleased(Fixture.LMB);
				if (Fixture.ActivationCount == Before)
				{
					Violations.Add(FString::Printf(TEXT("[%s] click after releasing everything activated nothing (aiming=%d)"),
						*Description.TrimEnd(), Fixture.IsAiming()));
				}
			}

			// 다음 시퀀스를 위해 초기화한다.
			Fixture.ASC->CancelAllAbilities();
			Fixture.ASC->RemoveLooseGameplayTag(RollingTag, Fixture.ASC->GetTagCount(RollingTag));
			++SequencesRun;
		}
	}

	AddInfo(FString::Printf(TEXT("Ran %d input sequences, %d violations"), SequencesRun, Violations.Num()));
	for (int32 i = 0; i < FMath::Min(Violations.Num(), 15); ++i)
	{
		AddError(Violations[i]);
	}
	return Violations.IsEmpty();
}

// ---- 공격 유지 -> Q(수류탄) -> 다시 클릭 ---------------------------------------------------------
// 실제 플레이어 BP(몽타주/애님 포함)와 월드 틱으로 진행한다. 상태 변화는 AddInfo로 모두 남긴다.
namespace MetropiaShotgunActivationTests
{
void RunHoldFireGrenadeClickScenario(FAutomationTestBase& Test, bool bReleaseFireDuringGrenade)
{
	FFixture Fixture(/*bRealCharacter=*/true);
	if (!Test.TestTrue(TEXT("Fixture ready with the real player blueprint"), Fixture.IsReady() && Fixture.GrenadeClass && Fixture.ReloadClass))
	{
		return;
	}
	Fixture.AddWeapon(ShotgunItemId, 8, 32, 24);
	Fixture.AddGrenades(3);
	const FGameplayTag QTag = FMetropiaGameplayTags::Get().InputTag_Q;
	const FGameplayTag RollingTag = FMetropiaGameplayTags::Get().State_Rolling;
	(void)RollingTag;

	bool bFireDown = false;
	auto HoldFire = [&]() { if (bFireDown) { Fixture.ASC->InputTagHeld(Fixture.LMB); } };
	auto Snapshot = [&](const TCHAR* Label) { Test.AddInfo(FString::Printf(TEXT("%s: %s"), Label, *Fixture.StateString())); };

	// 1) 공격 버튼을 꾹 누른다.
	bFireDown = true;
	Fixture.ASC->InputTagPressed(Fixture.LMB);
	Fixture.Step(0.4f, HoldFire);
	Snapshot(TEXT("1 holding fire"));
	if (!Test.TestTrue(TEXT("Setup: holding LMB started the real fire path"), Fixture.ActivationCount > 0))
	{
		return;
	}

	// 2) Q로 수류탄을 던진다 (공격 버튼은 계속 누른 채).
	const int32 BeforeGrenade = Fixture.ActivationCount;
	Fixture.ASC->InputTagPressed(QTag);
	Fixture.ASC->InputTagHeld(QTag);
	Fixture.ASC->InputTagReleased(QTag);
	Snapshot(TEXT("2 grenade requested"));
	Fixture.Step(0.2f, HoldFire);
	Snapshot(TEXT("2b grenade casting"));
	FGameplayAbilitySpec* GrenadeSpec = Fixture.ASC->FindAbilitySpecFromClass(Fixture.GrenadeClass);
	Test.TestTrue(TEXT("Grenade ability activated"), GrenadeSpec && (GrenadeSpec->IsActive() || Fixture.ActivationCount > BeforeGrenade));

	if (bReleaseFireDuringGrenade)
	{
		bFireDown = false;
		Fixture.ASC->InputTagReleased(Fixture.LMB);
	}

	// 3) 수류탄 몽타주(0.8초)가 끝날 때까지 기다린다.
	Fixture.Step(1.2f, HoldFire);
	Snapshot(TEXT("3 after grenade"));
	Test.TestFalse(TEXT("State.SkillCasting is gone after the grenade montage"),
		Fixture.ASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_SkillCasting));

	// 4) 공격 버튼을 완전히 뗀다.
	if (bFireDown)
	{
		bFireDown = false;
		Fixture.ASC->InputTagReleased(Fixture.LMB);
	}
	Fixture.Step(0.6f, HoldFire);
	Snapshot(TEXT("4 all released"));
	Test.TestFalse(TEXT("No LMB ability is left active once everything is released"),
		(Fixture.ShotgunSpec() && Fixture.ShotgunSpec()->IsActive()) || (Fixture.SpreadSpec() && Fixture.SpreadSpec()->IsActive()));

	// 5) 다시 클릭한다.
	const int32 BeforeClick = Fixture.ActivationCount;
	Fixture.ASC->InputTagPressed(Fixture.LMB);
	Fixture.ASC->InputTagHeld(Fixture.LMB);
	Fixture.Step(0.1f, [&]() { Fixture.ASC->InputTagHeld(Fixture.LMB); });
	Fixture.ASC->InputTagReleased(Fixture.LMB);
	Snapshot(TEXT("5 clicked again"));
	Test.TestTrue(TEXT("Clicking again after the grenade starts a new shot"), Fixture.ActivationCount > BeforeClick);
}
}

// 기준 테스트: 실제 BP로 클릭 한 번(눌렀다 뗌) 후 몽타주가 끝나면 샷건 어빌리티도 끝나야 한다.
// 이게 실패하면 아래 수류탄 시나리오의 "남아 있음"은 수류탄과 무관하게 샷건 종료 경로 문제이거나 테스트 환경 문제다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunRealMontageSingleClickTest,
	"Metropia.Shotgun.Grenade.BaselineSingleClickEndsWithMontage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunRealMontageSingleClickTest::RunTest(const FString& Parameters)
{
	using namespace MetropiaShotgunActivationTests;
	FFixture Fixture(/*bRealCharacter=*/true);
	if (!TestTrue(TEXT("Fixture ready with the real player blueprint"), Fixture.IsReady()))
	{
		return false;
	}
	Fixture.AddWeapon(ShotgunItemId, 8, 32, 24);

	Fixture.ASC->InputTagPressed(Fixture.LMB);
	Fixture.ASC->InputTagReleased(Fixture.LMB);
	AddInfo(FString::Printf(TEXT("t=0.00 after click: %s"), *Fixture.StateString()));
	for (int32 Index = 1; Index <= 8; ++Index)
	{
		Fixture.Step(0.1f, []() {});
		AddInfo(FString::Printf(TEXT("t=%.2f: %s"), 0.1f * Index, *Fixture.StateString()));
	}
	Fixture.Step(1.0f, []() {});
	AddInfo(FString::Printf(TEXT("t=1.80: %s"), *Fixture.StateString()));
	TestTrue(TEXT("The click activated a shot"), Fixture.ActivationCount >= 1);
	TestFalse(TEXT("Shotgun ability ended after its montage finished"), Fixture.ShotgunSpec() && Fixture.ShotgunSpec()->IsActive());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunGrenadeHeldFireTest,
	"Metropia.Shotgun.Grenade.HoldFireThenGrenadeKeepHoldingThenClick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunGrenadeHeldFireTest::RunTest(const FString& Parameters)
{
	MetropiaShotgunActivationTests::RunHoldFireGrenadeClickScenario(*this, /*bReleaseFireDuringGrenade=*/false);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunGrenadeReleaseDuringTest,
	"Metropia.Shotgun.Grenade.HoldFireThenGrenadeReleaseDuringThenClick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunGrenadeReleaseDuringTest::RunTest(const FString& Parameters)
{
	MetropiaShotgunActivationTests::RunHoldFireGrenadeClickScenario(*this, /*bReleaseFireDuringGrenade=*/true);
	return !HasAnyErrors();
}

// ---- 회귀: 몽타주 도중(특히 블렌드아웃 단계)에 다른 몽타주가 끼어들어도 샷건이 끝나야 한다 ------------------
// 샷건은 OnBlendOut을 듣지 않고 OnCompleted로만 끝난다. PlayMontageAndWait는 bAllowInterruptAfterBlendOut가
// false면 블렌드아웃이 시작된 뒤의 중단을 알리지 않아서, 그 구간(몽타주 0.533초 중 0.283초 이후)에 수류탄/구르기
// 몽타주가 들어오면 어빌리티가 활성으로 남고 이후 클릭이 모두 막혔다.
namespace MetropiaShotgunActivationTests
{
// 샷건 몽타주와 같은 슬롯 그룹이라 서로를 끊는 수류탄 몽타주를 쓴다. 구르기 몽타주는 다른 그룹이라
// 동시에 재생되어(끊지 않아) 이 시나리오의 인터럽트로 쓸 수 없다.
constexpr const TCHAR* InterruptingMontagePath = TEXT("/Game/Assets/Characters/Byori/Anims/Ability/AM_Byori_Granade.AM_Byori_Granade");

void RunMontageInterruptScenario(FAutomationTestBase& Test, float InterruptAtSeconds, bool bExpectBlendOutPhase)
{
	FFixture Fixture(/*bRealCharacter=*/true);
	if (!Test.TestTrue(TEXT("Fixture ready with the real player blueprint"), Fixture.IsReady()))
	{
		return;
	}
	Fixture.AddWeapon(ShotgunItemId, 8, 32, 24);
	UAnimMontage* InterruptingMontage = LoadObject<UAnimMontage>(nullptr, InterruptingMontagePath);
	if (!Test.TestNotNull(TEXT("Interrupting montage loads"), InterruptingMontage))
	{
		return;
	}

	Fixture.ASC->InputTagPressed(Fixture.LMB);
	Fixture.ASC->InputTagReleased(Fixture.LMB);
	Fixture.Step(InterruptAtSeconds, []() {});

	UAnimInstance* AnimInstance = Fixture.Player->GetMesh()->GetAnimInstance();
	if (!Test.TestNotNull(TEXT("Anim instance exists"), AnimInstance))
	{
		return;
	}
	// 블렌드아웃 중인 몽타주는 "활성 몽타주"로 잡히지 않는다. 이걸로 지금 어느 단계인지 확인한다.
	const bool bInBlendOutPhase = AnimInstance->GetCurrentActiveMontage() == nullptr;
	Test.AddInfo(FString::Printf(TEXT("Before interrupt (t=%.2f): %s"), InterruptAtSeconds, *Fixture.StateString()));
	Test.TestEqual(TEXT("Shotgun montage is in the expected phase when interrupted"), bInBlendOutPhase, bExpectBlendOutPhase);
	Test.TestTrue(TEXT("Shotgun ability is still active when interrupted"), Fixture.ShotgunSpec() && Fixture.ShotgunSpec()->IsActive());

	// 다른 몽타주(수류탄, 구르기 등)가 같은 슬롯에서 시작되는 것과 같다.
	AnimInstance->Montage_Play(InterruptingMontage);
	// 인터럽트 이후 1초 동안 0.1초 단위로 상태를 남긴다. "곧 끝나는지"와 "영영 안 끝나는지"를 가르기 위함이다.
	for (int32 Index = 1; Index <= 10; ++Index)
	{
		Fixture.Step(0.1f, []() {});
		Test.AddInfo(FString::Printf(TEXT("After interrupt +%.1fs: %s"), 0.1f * Index, *Fixture.StateString()));
	}
	Test.TestFalse(TEXT("Shotgun ability ends when another montage interrupts it"),
		Fixture.ShotgunSpec() && Fixture.ShotgunSpec()->IsActive());

	const int32 Before = Fixture.ActivationCount;
	Fixture.ASC->InputTagPressed(Fixture.LMB);
	Fixture.ASC->InputTagReleased(Fixture.LMB);
	Test.TestTrue(TEXT("The next click starts a new shot"), Fixture.ActivationCount > Before);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunInterruptEarlyTest,
	"Metropia.Shotgun.Interrupt.EarlyPhaseInterruptEndsAbility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunInterruptEarlyTest::RunTest(const FString& Parameters)
{
	MetropiaShotgunActivationTests::RunMontageInterruptScenario(*this, /*InterruptAtSeconds=*/0.1f, /*bExpectBlendOutPhase=*/false);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetropiaShotgunInterruptBlendOutTest,
	"Metropia.Shotgun.Interrupt.BlendOutPhaseInterruptEndsAbility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMetropiaShotgunInterruptBlendOutTest::RunTest(const FString& Parameters)
{
	MetropiaShotgunActivationTests::RunMontageInterruptScenario(*this, /*InterruptAtSeconds=*/0.4f, /*bExpectBlendOutPhase=*/true);
	return !HasAnyErrors();
}

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

