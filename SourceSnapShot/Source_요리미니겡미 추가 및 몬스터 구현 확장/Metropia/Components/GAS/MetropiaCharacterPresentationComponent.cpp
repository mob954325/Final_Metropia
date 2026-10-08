#include "MetropiaCharacterPresentationComponent.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Metropia/Player/MetropiaPlayerState.h"
#include "Metropia/UI/Character/MetropiaCharacterHealthBar.h"
#include "TimerManager.h"

UMetropiaCharacterPresentationComponent::UMetropiaCharacterPresentationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	OtherPlayerMaterials.Add(TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Assets/Characters/Mannequins/Materials/Quinn/MI_Quinn_01_Red.MI_Quinn_01_Red"))));
	OtherPlayerMaterials.Add(TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Assets/Characters/Mannequins/Materials/Quinn/MI_Quinn_02_Red.MI_Quinn_02_Red"))));
}

/**
 * @brief : 화면 표시와 관련된 초기 작업을 한 번에 실행합니다
 * @details :
 *			- 원래 머티리얼을 저장합니다
 *			- 현재 화면 기준 외형과 이름표를 갱신합니다
 *			- 머리 위 체력바가 이 캐릭터를 보도록 연결합니다
 */
void UMetropiaCharacterPresentationComponent::InitializePresentation()
{
	CacheSelfMaterials();
	RefreshAppearance();
	RequestAppearanceRefresh();
	RequestNameTagRefresh();
	InitializeCharacterHealthBar();
}

/**
 * @brief : 외형 갱신을 다음 틱으로 예약합니다
 * @details : 컨트롤러나 PlayerState에서 Possess / PlayerState 복제 직후 값이 아직 준비되지 않은 경우가 있어 한 틱 늦춰 처리합니다
 */
void UMetropiaCharacterPresentationComponent::RequestAppearanceRefresh()
{
	if (IsDedicatedServer())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &ThisClass::RefreshAppearance);
	}
}

/**
 * @brief : 네임태그 갱신을 다음 틱으로 예약합니다
 * @details :
 *			PlayerState의 이름 복제가 끝난 뒤 위젯에 반영되도록 하기 위한 흐름입니다
 *			플레이어 이름 복제 타이밍이 늦을 수 있어서 즉시가 아니라 예약 방식으로 처리합니다
 */
void UMetropiaCharacterPresentationComponent::RequestNameTagRefresh()
{
	if (IsDedicatedServer())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &ThisClass::RefreshNameTag);
	}
}

/**
 * @brief : 현재 보는 사람 기준으로 캐릭터 머티리얼을 적용합니다
 * @details :
 *			- 로컬 플레이어 자신이면 원래 머티리얼을 씁니다
 *			- 다른 플레이어면 OtherPlayerMaterials를 적용합니다
 */
void UMetropiaCharacterPresentationComponent::RefreshAppearance()
{
	if (IsDedicatedServer())
	{
		return;
	}

	AActor* Owner = GetOwner();
	ACharacter* Character = Cast<ACharacter>(Owner);
	USkeletalMeshComponent* MeshComponent = Character ? Character->GetMesh() : nullptr;
	if (!MeshComponent)
	{
		return;
	}

	CacheSelfMaterials();

	const int32 MaterialSlotCount = FMath::Min3(ViewerDependentMaterialSlotCount, MeshComponent->GetNumMaterials(), CachedSelfMaterials.Num());
	if (MaterialSlotCount <= 0)
	{
		return;
	}

	const bool bUseOtherPlayerMaterials = ShouldUseOtherPlayerMaterials();
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialSlotCount; ++MaterialIndex)
	{
		UMaterialInterface* MaterialToApply = CachedSelfMaterials.IsValidIndex(MaterialIndex)
			? CachedSelfMaterials[MaterialIndex]
			: nullptr;

		if (bUseOtherPlayerMaterials && OtherPlayerMaterials.IsValidIndex(MaterialIndex))
		{
			if (UMaterialInterface* OverrideMaterial = OtherPlayerMaterials[MaterialIndex].LoadSynchronous())
			{
				MaterialToApply = OverrideMaterial;
			}
		}

		if (MaterialToApply && MeshComponent->GetMaterial(MaterialIndex) != MaterialToApply)
		{
			MeshComponent->SetMaterial(MaterialIndex, MaterialToApply);
		}
	}
}

/**
 * @brief : 캐릭터의 원래 머티리얼을 저장합니다
 * @details :
 *		한 번만 캐시해서 이후 RefreshAppearance에서 계속 재사용합니다
 *		다른 플레이어 머티리얼을 적용했다가 다시 원래대로 돌릴 수 있게 보관합니다
 */
void UMetropiaCharacterPresentationComponent::CacheSelfMaterials()
{
	if (CachedSelfMaterials.Num() > 0)
	{
		return;
	}

	AActor* Owner = GetOwner();
	ACharacter* Character = Cast<ACharacter>(Owner);
	USkeletalMeshComponent* MeshComponent = Character ? Character->GetMesh() : nullptr;
	if (!MeshComponent)
	{
		return;
	}

	const int32 MaterialSlotCount = FMath::Min(ViewerDependentMaterialSlotCount, MeshComponent->GetNumMaterials());
	CachedSelfMaterials.Reset();
	CachedSelfMaterials.Reserve(MaterialSlotCount);

	for (int32 MaterialIndex = 0; MaterialIndex < MaterialSlotCount; ++MaterialIndex)
	{
		CachedSelfMaterials.Add(MeshComponent->GetMaterial(MaterialIndex));
	}
}

/**
 * @brief : 다른 플레이어용 머티리얼을 써야 하는지 판단합니다
 * @details :
 *		여러 경로로 로컬 조종 여부를 확인해서 자기 자신에게 색이 바뀌지 않도록 합니다
 *		로컬로 조종 중인 Pawn이면 false, 남의 캐릭터면 true를 반환합니다
 */
bool UMetropiaCharacterPresentationComponent::ShouldUseOtherPlayerMaterials() const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn)
	{
		return false;
	}

	if (OwnerPawn->IsLocallyControlled())
	{
		return false;
	}

	if (const AController* CurController = OwnerPawn->GetController())
	{
		if (CurController->IsLocalController())
		{
			return false;
		}
	}

	if (const APlayerController* LocalPlayerController = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (LocalPlayerController->GetPawn() == OwnerPawn)
		{
			return false;
		}
	}

	return true;
}

/**
 * @brief : 이름표로 사용할 WidgetComponent를 찾습니다
 * @details :
 *			- 이름에 NameTag가 들어간 컴포넌트를 우선 사용합니다
 *			- 못 찾으면 첫 번째 WidgetComponent를 fallback으로 사용합니다
 */
UWidgetComponent* UMetropiaCharacterPresentationComponent::FindNameTagWidgetComponent()
{
	if (IsValid(CachedNameTagWidgetComponent))
	{
		return CachedNameTagWidgetComponent;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	TArray<UWidgetComponent*> WidgetComponents;
	Owner->GetComponents<UWidgetComponent>(WidgetComponents);

	for (UWidgetComponent* WidgetComponent : WidgetComponents)
	{
		if (WidgetComponent && WidgetComponent->GetName().Contains(TEXT("NameTag")))
		{
			CachedNameTagWidgetComponent = WidgetComponent;
			return CachedNameTagWidgetComponent;
		}
	}

	if (WidgetComponents.Num() > 0)
	{
		CachedNameTagWidgetComponent = WidgetComponents[0];
	}

	return CachedNameTagWidgetComponent;
}

/**
 * @brief : 네임태그 텍스트를 PlayerState 이름으로 갱신합니다
 * @details :
 *			TextBlock_PlayerName이라는 이름의 TextBlock을 찾아 직접 값을 넣습니다
 *			위젯 바인딩 대신 직접 TextBlock 값을 넣어 로컬 값으로 덮이는 문제를 막습니다
 */
void UMetropiaCharacterPresentationComponent::RefreshNameTag()
{
	if (IsDedicatedServer())
	{
		return;
	}

	UWidgetComponent* NameTagWidgetComponent = FindNameTagWidgetComponent();
	if (!NameTagWidgetComponent)
	{
		return;
	}

	if (!NameTagWidgetComponent->GetUserWidgetObject())
	{
		NameTagWidgetComponent->InitWidget();
	}

	UUserWidget* NameTagWidget = NameTagWidgetComponent->GetUserWidgetObject();
	if (!NameTagWidget || !NameTagWidget->WidgetTree)
	{
		return;
	}

	UTextBlock* PlayerNameTextBlock = Cast<UTextBlock>(NameTagWidget->WidgetTree->FindWidget(TEXT("TextBlock_PlayerName")));
	if (!PlayerNameTextBlock)
	{
		return;
	}

	FText PlayerNameText = FText::FromString(TEXT("UnknownDevice"));
	if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		if (const AMetropiaPlayerState* MetropiaPlayerState = OwnerPawn->GetPlayerState<AMetropiaPlayerState>())
		{
			PlayerNameText = MetropiaPlayerState->GetReplicatedPlayerNameText();
		}
	}

	PlayerNameTextBlock->SetText(PlayerNameText);
}

/**
 * @brief : 캐릭터 머리 위 체력바 위젯을 찾습니다
 * @details :
 *		모든 WidgetComponent를 확인해서 UMetropiaCharacterHealthBar 타입인 위젯을 캐시합니다
 *		WidgetComponent 안의 UserWidget이 UMetropiaCharacterHealthBar인지 확인합니다
 */
UMetropiaCharacterHealthBar* UMetropiaCharacterPresentationComponent::FindCharacterHealthBarWidget()
{
	if (IsValid(CachedCharacterHealthBar))
	{
		return CachedCharacterHealthBar;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	TArray<UWidgetComponent*> WidgetComponents;
	Owner->GetComponents<UWidgetComponent>(WidgetComponents);

	for (UWidgetComponent* WidgetComponent : WidgetComponents)
	{
		if (!WidgetComponent)
		{
			continue;
		}

		if (!WidgetComponent->GetUserWidgetObject())
		{
			WidgetComponent->InitWidget();
		}

		if (UMetropiaCharacterHealthBar* HealthBar = Cast<UMetropiaCharacterHealthBar>(WidgetComponent->GetUserWidgetObject()))
		{
			CachedCharacterHealthBar = HealthBar;
			return CachedCharacterHealthBar;
		}
	}

	return nullptr;
}

/**
 * @brief : 머리 위 체력바가 이 캐릭터의 체력을 읽도록 연결합니다
 * @details :
 *		각 WidgetComponent를 초기화한 뒤 HealthBar 타입이면 OwnerCharacter를 지정합니다
 *		각 캐릭터 위젯이 자기 캐릭터의 체력을 읽게 만드는 초기화함수 입니다
 */
void UMetropiaCharacterPresentationComponent::InitializeCharacterHealthBar()
{
	if (IsDedicatedServer())
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	TArray<UWidgetComponent*> WidgetComponents;
	Owner->GetComponents<UWidgetComponent>(WidgetComponents);

	for (UWidgetComponent* WidgetComponent : WidgetComponents)
	{
		if (!WidgetComponent)
		{
			continue;
		}

		WidgetComponent->InitWidget();
		if (UMetropiaCharacterHealthBar* HealthBar = Cast<UMetropiaCharacterHealthBar>(WidgetComponent->GetUserWidgetObject()))
		{
			HealthBar->SetOwnerCharacter(Cast<ACharacter>(Owner));
		}
	}
}

/**
 * @brief : 전용 서버인지 확인합니다
 * @details :
 *		서버에는 화면과 위젯이 없으므로 표시 관련 로직을 건너뛰기 위해 사용합니다
 */
bool UMetropiaCharacterPresentationComponent::IsDedicatedServer() const
{
	const AActor* Owner = GetOwner();
	return Owner && Owner->GetNetMode() == NM_DedicatedServer;
}
