#include "MetropiaFootstepDustComponent.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Metropia/GameInstance/MetropiaNiagaraFunctionLibrary.h"
#include "Metropia/Niagara/MetropiaNiagaraSubsystem.h"

UMetropiaFootstepDustComponent::UMetropiaFootstepDustComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

bool UMetropiaFootstepDustComponent::ShouldEmitPuff(
	const float Speed,
	const float DeltaTime,
	const float InSpeedThreshold,
	const float InDistancePerPuff,
	float& InOutAccumulatedDistance)
{
	if (Speed < InSpeedThreshold || DeltaTime <= 0.f)
	{
		InOutAccumulatedDistance = 0.f;
		return false;
	}

	// 보폭이 0이면 매 프레임 터진다. 설정 실수를 조용히 무시하는 편이 안전하다.
	if (InDistancePerPuff <= 0.f)
	{
		return false;
	}

	InOutAccumulatedDistance += Speed * DeltaTime;
	if (InOutAccumulatedDistance < InDistancePerPuff)
	{
		return false;
	}

	InOutAccumulatedDistance -= InDistancePerPuff;
	return true;
}

void UMetropiaFootstepDustComponent::TickComponent(
	const float DeltaTime,
	const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	// 공중에서는 발이 땅에 없으므로 먼지가 나지 않는다.
	const UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement();
	if (IsValid(Movement) && Movement->IsFalling())
	{
		AccumulatedDistance = 0.f;
		return;
	}

	const float Speed = OwnerCharacter->GetVelocity().Size2D();
	if (ShouldEmitPuff(Speed, DeltaTime, SpeedThreshold, DistancePerPuff, AccumulatedDistance))
	{
		SpawnPuff();
	}
}

FVector UMetropiaFootstepDustComponent::ComputeFeetLocation() const
{
	const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!IsValid(OwnerCharacter))
	{
		return FVector::ZeroVector;
	}

	const UCapsuleComponent* Capsule = OwnerCharacter->GetCapsuleComponent();
	const float HalfHeight = IsValid(Capsule) ? Capsule->GetScaledCapsuleHalfHeight() : 0.f;
	const FVector CapsuleBottom = OwnerCharacter->GetActorLocation() - FVector(0.f, 0.f, HalfHeight);

	const UWorld* World = GetWorld();
	if (!IsValid(World) || GroundTraceDistance <= 0.f)
	{
		return CapsuleBottom;
	}

	FHitResult Hit;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerCharacter);

	const bool bHit = World->LineTraceSingleByChannel(
		Hit,
		CapsuleBottom + FVector(0.f, 0.f, GroundTraceDistance * 0.5f),
		CapsuleBottom - FVector(0.f, 0.f, GroundTraceDistance),
		ECC_Visibility,
		QueryParams);

	return bHit ? Hit.ImpactPoint : CapsuleBottom;
}

void UMetropiaFootstepDustComponent::SpawnPuff()
{
	// 1차: 값싼 체크로 태그 자체가 비어 있는 경우를 먼저 거른다.
	// 태그를 아예 지정하지 않은 것은 "이 캐릭터는 먼지를 쓰지 않는다"는 의도이므로
	// 경고하지 않는다.
	if (!DustNiagaraTag.IsValid())
	{
		return;
	}

	// 2차: 태그는 등록돼 있어도(Niagara.Cooking.FootstepDust는 DefaultGameplayTags.ini에
	// 이미 등록됨) 데이터 에셋에 아직 행이 매핑되지 않은 상태일 수 있다. 디자이너 워크플로우가
	// "BP에 태그 지정" → "데이터 에셋에 행 추가"를 별개 단계로 두기 때문에, 이 미매핑 상태를
	// 실제로 거쳐가게 된다. SpawnNiagaraAtLocation에 곧장 위임하면 매핑 안 됐을 때
	// MetropiaNiagaraSubsystem.cpp:95의 경고가 뜨는데, 이 경로는 걷는 동안 보폭마다
	// 반복 호출되므로 로그가 매 프레임 쏟아진다. GetNiagaraEntry는 로그를 남기지 않으므로
	// 여기서 먼저 조용히 확인한다. 서빙 반짝임·화덕 이펙트처럼 1회성으로 호출되는 다른
	// 스폰 지점은 매핑 누락 시 경고가 곧 유용한 진단이라 이 처리를 하지 않는다 — 발밑 먼지만
	// 예외적으로 더 조용하게 다루는 것이다.
	// 다만 완전히 침묵하면 오배선을 알아챌 방법이 없어진다(실제로 그 일이 있었다).
	// 컴포넌트당 딱 한 번만 경고를 남겨 범람은 막고 원인은 보이게 한다.
	FMetropiaNiagaraEntry Entry;
	UMetropiaNiagaraSubsystem* NiagaraSubsystem = UMetropiaNiagaraFunctionLibrary::GetMetropiaNiagaraSubsystem(this);
	if (!IsValid(NiagaraSubsystem) || !NiagaraSubsystem->GetNiagaraEntry(DustNiagaraTag, Entry))
	{
		if (!bWarnedMissingNiagaraEntry)
		{
			bWarnedMissingNiagaraEntry = true;
			UE_LOG(LogTemp, Warning,
				TEXT("UMetropiaFootstepDustComponent: 태그 %s에 해당하는 나이아가라 항목을 찾지 못했습니다. ")
				TEXT("DA_MeropiaNiagara에 이 태그 행이 있는지, 그 행의 Niagara System이 비어 있지 않은지 확인하세요. ")
				TEXT("Owner=%s (이 경고는 컴포넌트당 한 번만 표시됩니다)"),
				*DustNiagaraTag.ToString(), *GetNameSafe(GetOwner()));
		}
		return;
	}

	const AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	// 먼지가 진행 방향 뒤로 퍼지도록 속도의 반대 방향을 향하게 한다.
	const FVector Velocity = OwnerActor->GetVelocity();
	const FRotator PuffRotation = Velocity.IsNearlyZero()
		? FRotator::ZeroRotator
		: (-Velocity).Rotation();

	UMetropiaNiagaraFunctionLibrary::SpawnNiagaraAtLocation(
		this, DustNiagaraTag, ComputeFeetLocation(), PuffRotation, DustScale);
}
