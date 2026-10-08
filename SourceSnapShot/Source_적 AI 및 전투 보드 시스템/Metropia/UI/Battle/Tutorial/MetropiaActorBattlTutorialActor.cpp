#include "MetropiaActorBattlTutorialActor.h"

#include "MetropiaTutorialImageDataAsset.h"
#include "MetropiaTutorialImagePopupWidget.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Metropia/Enemy/MetropiaEnemyCharacterBase.h"
#include "Metropia/Interface/MetropiaCombatInterface.h"

AMetropiaActorBattlTutorialActor::AMetropiaActorBattlTutorialActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void AMetropiaActorBattlTutorialActor::BeginPlay()
{
	Super::BeginPlay();
}

void AMetropiaActorBattlTutorialActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AMetropiaActorBattlTutorialActor::CreateTutorialTextureByIndex(int32 Index)
{
	if (!IsValidTutorialIndex(Index))
	{
		return;
	}

	if (!TutorialWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("TutorialWidgetClass is null."));
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PlayerController)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayerController is null."));
		return;
	}

	UTexture2D* TutorialTexture = TutorialDataAsset->TutorialImages[Index];
	if (!TutorialTexture)
	{
		return;
	}

	// 이미 위젯이 있다면 재사용
	if (!CurrentTutorialWidget)
	{
		CurrentTutorialWidget = CreateWidget<UMetropiaTutorialImagePopupWidget>(
			PlayerController,
			TutorialWidgetClass
		);

		if (!CurrentTutorialWidget)
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to create Tutorial Widget."));
			return;
		}

		CurrentTutorialWidget->OnTutorialWidgetClicked.AddDynamic(
			this,
			&AMetropiaActorBattlTutorialActor::HandleTutorialWidgetClicked
		);

		CurrentTutorialWidget->AddToViewport();
	}

	CurrentTutorialWidget->SetTutorialTexture(TutorialTexture);
	CurrentTutorialIndex = Index;
}

void AMetropiaActorBattlTutorialActor::RemoveTutorialTextureByIndex(int32 Index)
{
	// 현재 표시 중인 Index와 다르면 제거하지 않음
	if (CurrentTutorialIndex != Index)
	{
		UE_LOG(LogTemp, Warning, TEXT("Remove failed. Current Index: %d, Requested Index: %d"),
			CurrentTutorialIndex,
			Index
		);

		return;
	}

	RemoveCurrentTutorialTexture();
}

void AMetropiaActorBattlTutorialActor::RemoveCurrentTutorialTexture()
{
	if (CurrentTutorialWidget)
	{
		CurrentTutorialWidget->OnTutorialWidgetClicked.RemoveDynamic(
			this,
			&AMetropiaActorBattlTutorialActor::HandleTutorialWidgetClicked
		);

		CurrentTutorialWidget->RemoveFromParent();
		CurrentTutorialWidget = nullptr;
	}

	CurrentTutorialIndex = INDEX_NONE;
}

void AMetropiaActorBattlTutorialActor::ShowNextTutorialTexture()
{
	if (!TutorialDataAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("TutorialDataAsset is null."));
		return;
	}

	int32 NextIndex = 0;

	if (CurrentTutorialIndex != INDEX_NONE)
	{
		NextIndex = CurrentTutorialIndex + 1;
	}

	if (!TutorialDataAsset->TutorialImages.IsValidIndex(NextIndex))
	{
		RemoveCurrentTutorialTexture();
		return;
	}

	CreateTutorialTextureByIndex(NextIndex);
}

void AMetropiaActorBattlTutorialActor::CheckEnemyArray()
{
	if (bIsPlayCombatParmingTutorial) return;
	
	// 적이 다 죽으면 5번 호출
	if (targets.IsEmpty()) return;
	
	int deadCount = 0;
	for (TObjectPtr<AMetropiaEnemyCharacterBase> Target : targets)
	{
		if (Target && Target->GetClass()->ImplementsInterface(UMetropiaCombatInterface::StaticClass()))
		{
			if (Target->Execute_IsDead(Target))
			{
				deadCount++;
			}
		}
	}
	
	if (deadCount == targets.Num())
	{
		CreateTutorialTextureByIndex(5);
		bIsPlayCombatParmingTutorial = true;
	}
}

bool AMetropiaActorBattlTutorialActor::IsValidTutorialIndex(int32 Index) const
{
	if (!TutorialDataAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("TutorialDataAsset is null."));
		return false;
	}

	if (!TutorialDataAsset->TutorialImages.IsValidIndex(Index))
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid Tutorial Index: %d"), Index);
		return false;
	}

	if (!TutorialDataAsset->TutorialImages[Index])
	{
		UE_LOG(LogTemp, Warning, TEXT("Tutorial Texture is null. Index: %d"), Index);
		return false;
	}

	return true;
}

void AMetropiaActorBattlTutorialActor::HandleTutorialWidgetClicked()
{
	if (bAdvanceOnClick)
	{
		if (ClickAdvanceLastIndex != INDEX_NONE && CurrentTutorialIndex >= ClickAdvanceLastIndex)
		{
			RemoveCurrentTutorialTexture();
			return;
		}

		ShowNextTutorialTexture();
		return;
	}

	RemoveCurrentTutorialTexture();
}