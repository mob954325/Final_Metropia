#include "MetropiaMouseBeam.h"

#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Metropia/GameInstance/MetropiaMathLibrary.h"

namespace MetropiaMouseBeamParam
{
	const FName BeamStart(TEXT("User.BeamStart"));
	const FName BeamEnd(TEXT("User.LazerEnd")); // Niagara 파라미터 이름이 LazerEnd임.
}

UMetropiaMouseBeam::UMetropiaMouseBeam()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UMetropiaMouseBeam::BeginPlay()
{
	Super::BeginPlay();

	CreateBeamComponent();
	DeactivateBeam();
}

void UMetropiaMouseBeam::TickComponent(float DeltaTime, ELevelTick TickType,
                                       FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateBeam();
}

void UMetropiaMouseBeam::SetWeaponComponent(USkeletalMeshComponent* InWeaponComponent)
{
	WeaponComponent = InWeaponComponent;
}

void UMetropiaMouseBeam::SetBeamEnabled(bool bInEnabled)
{
	bBeamEnabled = bInEnabled;

	if (!bBeamEnabled)
	{
		DeactivateBeam();
	}
}

void UMetropiaMouseBeam::CreateBeamComponent()
{
	if (BeamComponent || !BeamSystem || !GetOwner())
	{
		return;
	}

	BeamComponent = NewObject<UNiagaraComponent>(GetOwner(), TEXT("MouseBeamNiagara"));
	if (!BeamComponent)
	{
		return;
	}

	BeamComponent->SetAsset(BeamSystem);
	BeamComponent->SetAutoActivate(false);

	USceneComponent* AttachParent = WeaponComponent ? Cast<USceneComponent>(WeaponComponent.Get()) : GetOwner()->GetRootComponent();
	if (AttachParent)
	{
		BeamComponent->SetupAttachment(AttachParent);
	}

	GetOwner()->AddInstanceComponent(BeamComponent);
	BeamComponent->RegisterComponent();
}

void UMetropiaMouseBeam::UpdateBeam()
{
	if (!CanUseBeam())
	{
		DeactivateBeam();
		return;
	}

	CreateBeamComponent();
	if (!BeamComponent)
	{
		return;
	}

	const FVector BeamStart = WeaponComponent->GetSocketLocation(MuzzleSocketName);

	FVector TargetLocation = FVector::ZeroVector;
	if (!GetMouseTargetLocation(TargetLocation))
	{
		DeactivateBeam();
		return;
	}

	// 기본값은 false. true로 켜면 실제 투사체 조준 방향과 달라질 수 있다.
	if (bUseMuzzleHeightForAim)
	{
		TargetLocation.Z = BeamStart.Z;
	}

	FVector BeamEnd = TargetLocation;
	const FVector StartToEnd = BeamEnd - BeamStart;
	const float StartToEndSizeSquared = StartToEnd.SizeSquared();

	if (StartToEndSizeSquared <= KINDA_SMALL_NUMBER)
	{
		DeactivateBeam();
		return;
	}

	const float MaxRangeSquared = BeamRange * BeamRange;
	if (StartToEndSizeSquared > MaxRangeSquared)
	{
		BeamEnd = BeamStart + StartToEnd.GetSafeNormal() * BeamRange;
	}

	if (!BeamComponent->IsActive())
	{
		BeamComponent->SetVisibility(true, true);
		BeamComponent->Activate(true);
	}

	BeamComponent->SetVariableVec3(MetropiaMouseBeamParam::BeamStart, BeamStart);
	BeamComponent->SetVariableVec3(MetropiaMouseBeamParam::BeamEnd, BeamEnd);

	if (bDrawDebugBeam)
	{
		DrawDebugLine(GetWorld(), BeamStart, BeamEnd, FColor::Red, false, 0.0f, 0, 1.5f);
	}
}

void UMetropiaMouseBeam::DeactivateBeam()
{
	if (!BeamComponent)
	{
		return;
	}

	if (BeamComponent->IsActive())
	{
		BeamComponent->DeactivateImmediate();
	}

	BeamComponent->SetVisibility(false, true);
}

bool UMetropiaMouseBeam::CanUseBeam() const
{
	if (!bBeamEnabled || !GetWorld())
	{
		return false;
	}

	if (bOnlyLocalPlayer && !IsOwnerLocallyControlled())
	{
		return false;
	}

	if (!WeaponComponent || !WeaponComponent->GetSkeletalMeshAsset())
	{
		return false;
	}

	return WeaponComponent->DoesSocketExist(MuzzleSocketName);
}

bool UMetropiaMouseBeam::GetMouseTargetLocation(FVector& OutTargetLocation) const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn)
	{
		return false;
	}

	APlayerController* PlayerController = Cast<APlayerController>(OwnerPawn->GetController());
	if (!PlayerController)
	{
		return false;
	}

	// UMetropiaTargetDataUnderMouse::SendMouseCursorData와 같은 형태로 가져온다.
	FHitResult CursorHit;
	PlayerController->GetHitResultUnderCursor(MouseTraceChannel.GetValue(), true, CursorHit);

	// 총알(UMetropiaRangedAttack)과 동일한 하이브리드 조준점을 사용해 레이저가 실제 탄착 방향과 일치하도록 한다.
	// 커서 광선이 유효하면(트레이스 수행됨) 광선-평면 교차로 조준점을 구한다. 지면/허공 모두 처리.
	if (!CursorHit.TraceStart.Equals(CursorHit.TraceEnd))
	{
		const float CharacterZ = OwnerPawn->GetActorLocation().Z;
		OutTargetLocation = UMetropiaMathLibrary::CalculateHybridAimPosition(CursorHit, CharacterZ);
		return true;
	}

	// 커서 Trace가 아무것도 못 잡은 예외 상황용 fallback.
	FVector MouseWorldLocation = FVector::ZeroVector;
	FVector MouseWorldDirection = FVector::ZeroVector;
	if (PlayerController->DeprojectMousePositionToWorld(MouseWorldLocation, MouseWorldDirection))
	{
		OutTargetLocation = MouseWorldLocation + MouseWorldDirection * BeamRange;
		return true;
	}

	return false;
}

bool UMetropiaMouseBeam::IsOwnerLocallyControlled() const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	return OwnerPawn && OwnerPawn->IsLocallyControlled();
}
