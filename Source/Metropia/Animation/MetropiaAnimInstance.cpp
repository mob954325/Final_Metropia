/*
* [261029] 조준 리그 세기를 IdleAimRigAlpha~1 블렌드로 바꿔 평소에도 리그 적용, 사망·구르기 중에는 끔
* @date 2026-10-29
* [261028] 조준점과 탄 방향 불일치로 고정 기준 변경 취소, 리그 입력을 실제 총구 기준으로 복원
* [261028] 리그 목표·높이·무기 보정을 캐릭터 고정 조준 기준에서 계산해 이전 IK 총구 위치의 되먹임 제거
* @date 2026-10-28
* [261027] 조준 리그 팔 목표(AimRigTarget)를 보간해 몸이 확 돌 때 팔·총·레이저가 튀지 않게 함(KAN-1086)
* [261001] 탈것 볼륨 안에서 KawaiiPhysics 이동량을 끄는 요청 함수 추가
*/

/**
* @class : Animation Blueprint 기본 로직 클래스
 * @details :
 * 		만든 이유? 새로운 Skeletal Mesh의 애니메이션 애셋을 생성할 때
 * 		중복되는 기능을 사용할 수 있게 하기 위함입니다
 * @authors : 이창진
 * @date 2026-10-01
 */

#include "MetropiaAnimInstance.h"

#include "Metropia/Character/MetropiaCharacter.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KismetAnimationLibrary.h"
#include "AnimationRuntime.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DateTime.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"

// ---- 무기별 조준 IK 조절 도우미 ( 261022 : KAN-1031 ) ----
// 사람이 무기마다 숫자를 맞출 수 있게, 게임을 켠 채 지금 값·오차·추천값을 보여 주고 임시로 더해 볼 수 있게 한다.
// 맞는 값을 찾으면 ABP "무기별 조준 IK" 박스의 그 무기 가지 노드에 옮겨 적고, 아래 조절 값은 0으로 되돌린다.
static TAutoConsoleVariable<int32> CVarMetropiaDebugAimIK(
	TEXT("Metropia.Debug.AimIK"), 0,
	TEXT("1이면 무기별 조준 IK 디버그를 화면에 띄운다(지금 가지, 노드 숫자, 총구 각도 오차, 왼손 오차, 추천값, 월드 표시)."));
static TAutoConsoleVariable<float> CVarMetropiaAimIKTuneYaw(
	TEXT("Metropia.AimIK.TuneYaw"), 0.f, TEXT("조절용: 지금 무기 Make Weapon Aim Effector의 YawOffset에 임시로 더한다(도)."));
static TAutoConsoleVariable<float> CVarMetropiaAimIKTunePitch(
	TEXT("Metropia.AimIK.TunePitch"), 0.f, TEXT("조절용: PitchOffset에 임시로 더한다(도)."));
static TAutoConsoleVariable<float> CVarMetropiaAimIKTuneReach(
	TEXT("Metropia.AimIK.TuneReach"), 0.f, TEXT("조절용: ReachScale에 임시로 더한다(0.1 = 팔 10% 더 뻗음)."));
static TAutoConsoleVariable<FString> CVarMetropiaAimIKTuneOffset(
	TEXT("Metropia.AimIK.TuneOffset"), TEXT("0,0,0"), TEXT("조절용: 오른손 Effector Offset(컴포넌트 공간 cm, x,y,z)에 임시로 더한다."));
static TAutoConsoleVariable<FString> CVarMetropiaAimIKTuneLeft(
	TEXT("Metropia.AimIK.TuneLeftOffset"), TEXT("0,0,0"), TEXT("조절용: 왼손 Effector Offset(hand_r 뼈 공간 cm, x,y,z)에 임시로 더한다."));
static TAutoConsoleVariable<int32> CVarMetropiaAimIKOff(
	TEXT("Metropia.AimIK.Off"), 0, TEXT("확인용: 1이면 무기별 조준 IK를 끄고 애니메이션 자세 그대로 본다."));
static TAutoConsoleVariable<FString> CVarMetropiaAimIKTuneRightElbow(
	TEXT("Metropia.AimIK.TuneRightElbow"), TEXT("0,0,0"), TEXT("조절용: 오른팔꿈치 목표(오른어깨 기준 앞,바깥,위 cm)에 임시로 더한다."));
static TAutoConsoleVariable<FString> CVarMetropiaAimRigTuneHand(
	TEXT("Metropia.AimIK.TuneHand"), TEXT("0,0,0"), TEXT("조절용: 지금 무기의 HandOffset(조준 방향 기준 앞,오른쪽,위 cm)에 임시로 더한다."));
static TAutoConsoleVariable<float> CVarMetropiaAimRigTunePitchFollow(
	TEXT("Metropia.AimIK.TunePitchFollow"), -1.f, TEXT("조절용: 0~1이면 지금 무기의 PitchFollow를 이 값으로 바꿔 본다(0 = 총구 수평, 1 = 조준점 높이). -1 = 설정값."));
static TAutoConsoleVariable<float> CVarMetropiaAimRigTuneGripBlend(
	TEXT("Metropia.AimIK.TuneGripBlend"), -1.f, TEXT("조절용: 0~1이면 지금 무기의 LeftGripBlend를 이 값으로 바꿔 본다(0 = 애니메이션 왼손, 1 = 받침 소켓). -1 = 설정값."));
static TAutoConsoleVariable<FString> CVarMetropiaAimIKTuneLeftElbow(
	TEXT("Metropia.AimIK.TuneLeftElbow"), TEXT("0,0,0"), TEXT("조절용: 왼팔꿈치 목표(왼어깨 기준 앞,바깥,위 cm)에 임시로 더한다. 바깥을 키우면 팔꿈치가 옆으로 나온다."));

namespace MetropiaAimIKTune
{
	FVector ParseVector(const FString& Text)
	{
		TArray<FString> Parts;
		Text.ParseIntoArray(Parts, TEXT(","));
		return FVector(Parts.IsValidIndex(0) ? FCString::Atof(*Parts[0]) : 0.f,
			Parts.IsValidIndex(1) ? FCString::Atof(*Parts[1]) : 0.f,
			Parts.IsValidIndex(2) ? FCString::Atof(*Parts[2]) : 0.f);
	}
}

// 콘솔 Metropia.AimIK.Save: 지금 든 무기의 조준 IK 값을 파일로 저장한다(AI가 읽어 ABP에 반영). ( 261022 : KAN-1031 )
static FAutoConsoleCommandWithWorld GMetropiaAimIKSaveCommand(
	TEXT("Metropia.AimIK.Save"),
	TEXT("지금 든 무기의 조준 IK 값(노드 값 + 임시 조절 값 = 최종값, 오차)을 Saved/AimIKTuning/<소켓>.json에 저장한다."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		const APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
		const ACharacter* Character = PlayerController ? Cast<ACharacter>(PlayerController->GetPawn()) : nullptr;
		const UMetropiaAnimInstance* AnimInstance = Character && Character->GetMesh()
			? Cast<UMetropiaAnimInstance>(Character->GetMesh()->GetAnimInstance()) : nullptr;
		const FString Path = AnimInstance ? AnimInstance->SaveWeaponAimIKTuning() : FString();
		const FString Message = Path.IsEmpty() ? TEXT("[조준 IK] 저장 실패: 무기를 들고 조준 중인지 확인") : FString::Printf(TEXT("[조준 IK] 저장: %s"), *Path);
		UE_LOG(LogTemp, Display, TEXT("%s"), *Message);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(7399, 6.f, FColor::Green, Message, false, FVector2D(1.2f, 1.2f));
		}
	}));

float UMetropiaAnimInstance::ComputeMovementDirection(const FVector& Velocity, const FRotator& ActorRotation)
{
	return UKismetAnimationLibrary::CalculateDirection(Velocity, ActorRotation);
}

float UMetropiaAnimInstance::AdvanceAimPoseBlendAlpha(
	float CurrentAlpha,
	bool bWantAimPose,
	float DeltaSeconds,
	float BlendInSeconds,
	float BlendOutSeconds)
{
	const float TargetAlpha = bWantAimPose ? 1.f : 0.f;
	// 들어갈 때와 나갈 때 서로 다른 시간을 쓴다. 이 비대칭이 이번 개선의 핵심이다 —
	// 진입은 사격 몽타주가 덮어주므로 짧아도 되지만, 이탈은 그대로 노출되므로 길어야 한다.
	const float BlendSeconds = bWantAimPose ? BlendInSeconds : BlendOutSeconds;

	// 블렌드 시간이 0 이하면 보간 없이 즉시 목표에 도달한다(기존 Select Float와 같은 동작).
	if (BlendSeconds <= 0.f)
	{
		return TargetAlpha;
	}

	// 블렌드 시간은 0↔1 전체 구간을 지나는 데 걸리는 초다.
	// 바깥 Clamp는 목표를 넘어가는 오버슈트를, FMath::Max는 음수 DeltaSeconds에 알파가
	// 뒤로 가는 것을 막는다.
	const float MaxStep = FMath::Max(0.f, DeltaSeconds) / BlendSeconds;
	const float Step = FMath::Clamp(TargetAlpha - CurrentAlpha, -MaxStep, MaxStep);
	return FMath::Clamp(CurrentAlpha + Step, 0.f, 1.f);
}

float UMetropiaAnimInstance::ResolveMovementAnimationPlayRate(
	bool bIsReloading,
	float ReloadPlayRate,
	float DefaultPlayRate)
{
	const float SelectedPlayRate = bIsReloading ? ReloadPlayRate : DefaultPlayRate;
	return FMath::Max(0.f, SelectedPlayRate);
}

void UMetropiaAnimInstance::AddKawaiiMoveIgnoreRequest()
{
	++KawaiiMoveIgnoreRequestCount;
	KawaiiSkelCompMoveScale = FVector::ZeroVector;
}

void UMetropiaAnimInstance::RemoveKawaiiMoveIgnoreRequest()
{
	// 요청 도중 AnimInstance가 새로 만들어지면 카운트가 0부터 다시 시작하므로 음수로 내려가지 않게 막는다.
	KawaiiMoveIgnoreRequestCount = FMath::Max(0, KawaiiMoveIgnoreRequestCount - 1);
	if (KawaiiMoveIgnoreRequestCount == 0)
	{
		KawaiiSkelCompMoveScale = FVector::OneVector;
	}
}

void UMetropiaAnimInstance::UpdateWeaponAimIK(const AMetropiaCharacter* CombatCharacter)
{
	// 장착 무기 소켓 -> 가지 번호. 순서표에 없는 무기와 비전투 캐릭터는 0(IK 없음).
	WeaponAimIKIndex = 0;
	WeaponAimIKAlpha = 0.f;
	WeaponLeftHandIKAlpha = 0.f;
	bAimIKValid = false;
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	if (!IsValid(CombatCharacter) || !Mesh)
	{
		return;
	}
	const int32 SocketIndex = WeaponAimIKSockets.IndexOfByKey(CombatCharacter->GetEquippedWeaponSocketName());
	WeaponAimIKIndex = SocketIndex == INDEX_NONE ? 0 : SocketIndex + 1;
	if (WeaponAimIKAnimOnlySockets.Contains(CombatCharacter->GetEquippedWeaponSocketName()))
	{
		WeaponAimIKIndex = 0;
	}
	if (WeaponAimIKIndex == 0)
	{
		return;
	}

	// 조준점(몸통 회전·레이저와 같은 하이브리드 조준점)을 컴포넌트 공간으로. 조준하지 않으면 알파 0이라 값은 쓰이지 않는다.
	FVector AimWorld;
	if (!CombatCharacter->GetMouseAimTargetLocation(AimWorld))
	{
		return;
	}
	AimIKRawTargetWorld = AimWorld;

	// 커서가 몸 가까이 오면 어깨→조준점 방향이 옆·아래로 꺾여 팔이 벌어진다. 수평 거리는 최소값까지 밀어내고,
	// 몸 정면에서 좌우 각도를 제한한다. 높이(조준 높이)는 그대로 둔다.
	{
		const FVector Center = CombatCharacter->GetActorLocation();
		FVector Flat = AimWorld - Center;
		Flat.Z = 0.f;
		const FVector Forward = CombatCharacter->GetActorForwardVector().GetSafeNormal2D();
		FVector FlatDir = Flat.IsNearlyZero() ? Forward : Flat.GetSafeNormal();
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(FVector::CrossProduct(Forward, FlatDir).Z, FVector::DotProduct(Forward, FlatDir)));
		const float ClampedYaw = FMath::Clamp(Yaw, -AimIKMaxYawFromForward, AimIKMaxYawFromForward);
		FlatDir = Forward.RotateAngleAxis(ClampedYaw, FVector::UpVector);
		const float FlatDistance = FMath::Max(Flat.Size(), AimIKMinTargetDistance);
		AimWorld = FVector(Center.X, Center.Y, AimWorld.Z) + FlatDir * FlatDistance;
	}

	const FTransform ComponentToWorld = Mesh->GetComponentTransform();
	AimIKTargetCS = ComponentToWorld.InverseTransformPosition(AimWorld);
	// 지난 프레임 포즈(IK 적용 후)의 뼈 위치. IK는 팔 길이를 바꾸지 않으므로 다음 프레임에 그대로 써도 흔들리지 않는다.
	AimIKShoulderCS = Mesh->GetSocketTransform(AimIKUpperArmBone, RTS_Component).GetLocation();
	AimIKElbowCS = Mesh->GetSocketTransform(AimIKLowerArmBone, RTS_Component).GetLocation();
	AimIKHandCS = Mesh->GetSocketTransform(AimIKHandBone, RTS_Component).GetLocation();
	AimIKLeftElbowCS = Mesh->GetSocketTransform(AimIKLeftLowerArmBone, RTS_Component).GetLocation();
	AimIKLeftShoulderCS = Mesh->GetSocketTransform(AimIKLeftUpperArmBone, RTS_Component).GetLocation();
	bAimIKValid = true;
	WeaponAimIKAlpha = AimPoseBlendAlpha;
#if !UE_BUILD_SHIPPING
	if (CVarMetropiaAimIKOff.GetValueOnGameThread() != 0)
	{
		WeaponAimIKAlpha = 0.f;
	}
#endif

	// 왼손 받침: 무기 메시의 받침 소켓을 hand_r 뼈 공간으로 옮겨 둔다(무기/소켓이 바뀔 때만).
	// = 받침 소켓(무기 컴포넌트 공간) x 무기 부착 소켓(hand_r 기준, 스켈레톤 소켓)
	const FName AttachSocket = CombatCharacter->GetEquippedWeaponSocketName();
	const USkeletalMeshComponent* WeaponComponent = const_cast<AMetropiaCharacter*>(CombatCharacter)->GetWeaponMeshComponent();
	const USkeletalMesh* WeaponMesh = WeaponComponent ? WeaponComponent->GetSkeletalMeshAsset() : nullptr;
	if (WeaponMesh != CachedGripWeaponMesh.Get() || AttachSocket != CachedGripAttachSocket)
	{
		CachedGripWeaponMesh = WeaponMesh;
		CachedGripAttachSocket = AttachSocket;
		bLeftHandGripValid = false;
		const USkeleton* BodySkeleton = Mesh->GetSkeletalMeshAsset() ? Mesh->GetSkeletalMeshAsset()->GetSkeleton() : nullptr;
		const USkeletalMeshSocket* GripSocket = WeaponMesh ? WeaponMesh->FindSocket(LeftHandGripSocketName) : nullptr;
		const USkeletalMeshSocket* AttachSocketObject = BodySkeleton ? BodySkeleton->FindSocket(AttachSocket) : nullptr;
		if (GripSocket && AttachSocketObject)
		{
			const FReferenceSkeleton& WeaponRef = WeaponMesh->GetRefSkeleton();
			const int32 GripBone = WeaponRef.FindBoneIndex(GripSocket->BoneName);
			const FTransform GripBoneCS = GripBone != INDEX_NONE ? FAnimationRuntime::GetComponentSpaceTransformRefPose(WeaponRef, GripBone) : FTransform::Identity;
			const FTransform GripInWeapon = GripSocket->GetSocketLocalTransform() * GripBoneCS;
			LeftHandGripInHandR = (GripInWeapon * AttachSocketObject->GetSocketLocalTransform()).GetLocation();
			bLeftHandGripValid = true;
		}
	}
	WeaponLeftHandIKAlpha = bLeftHandGripValid ? WeaponAimIKAlpha : 0.f;

	// 조준 리그를 쓰는 무기는 리그 디버그(UpdateWeaponAimRig)가 대신 그린다.
	if (CVarMetropiaDebugAimIK.GetValueOnGameThread() != 0 && !IsWeaponAimRigDriving())
	{
		DrawWeaponAimIKDebug(CombatCharacter);
	}
}

FVector UMetropiaAnimInstance::MakeWeaponLeftHandEffector(const FVector Offset) const
{
	DebugLeftHandOffset = Offset;
	FVector FinalOffset = Offset;
#if !UE_BUILD_SHIPPING
	FinalOffset += MetropiaAimIKTune::ParseVector(CVarMetropiaAimIKTuneLeft.GetValueOnAnyThread());
#endif
	return LeftHandGripInHandR + FinalOffset;
}

UMetropiaAnimInstance::FAimIKTuningSnapshot UMetropiaAnimInstance::MakeAimIKTuningSnapshot(const AMetropiaCharacter* CombatCharacter) const
{
	FAimIKTuningSnapshot Snapshot;
	Snapshot.Socket = CombatCharacter ? CombatCharacter->GetEquippedWeaponSocketName() : NAME_None;
	Snapshot.Branch = WeaponAimIKIndex;
	Snapshot.NodeReach = DebugReachScale;
	Snapshot.NodeYaw = DebugYawOffset;
	Snapshot.NodePitch = DebugPitchOffset;
	Snapshot.NodeOffset = DebugEffectorOffset;
	Snapshot.NodeLeftOffset = DebugLeftHandOffset;
	Snapshot.NodeLeftElbow = DebugLeftElbowOffset;
#if !UE_BUILD_SHIPPING
	Snapshot.TuneReach = CVarMetropiaAimIKTuneReach.GetValueOnGameThread();
	Snapshot.TuneYaw = CVarMetropiaAimIKTuneYaw.GetValueOnGameThread();
	Snapshot.TunePitch = CVarMetropiaAimIKTunePitch.GetValueOnGameThread();
	Snapshot.TuneOffset = MetropiaAimIKTune::ParseVector(CVarMetropiaAimIKTuneOffset.GetValueOnGameThread());
	Snapshot.TuneLeftOffset = MetropiaAimIKTune::ParseVector(CVarMetropiaAimIKTuneLeft.GetValueOnGameThread());
	Snapshot.TuneLeftElbow = MetropiaAimIKTune::ParseVector(CVarMetropiaAimIKTuneLeftElbow.GetValueOnGameThread());
#endif

	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	if (!bAimIKValid || !Mesh || !CombatCharacter)
	{
		return Snapshot;
	}
	Snapshot.HandResidual = FVector::Distance(Mesh->GetSocketLocation(AimIKHandBone), Mesh->GetComponentTransform().TransformPosition(DebugEffectorCS));

	// 총구 방향 오차: 무기 원점->총구(높이 성분 제외)를 총열 방향으로 본다. 소켓 회전은 무기마다 제각각이라 쓰지 않는다.
	USkeletalMeshComponent* Weapon = const_cast<AMetropiaCharacter*>(CombatCharacter)->GetWeaponMeshComponent();
	const USkeletalMesh* WeaponMesh = Weapon ? Weapon->GetSkeletalMeshAsset() : nullptr;
	if (const USkeletalMeshSocket* MuzzleSocket = WeaponMesh ? WeaponMesh->FindSocket(TEXT("MuzzleSocket")) : nullptr)
	{
		const FVector MuzzleLocal = MuzzleSocket->RelativeLocation;
		Snapshot.Barrel = Weapon->GetComponentTransform().TransformVectorNoScale(FVector(MuzzleLocal.X, MuzzleLocal.Y, 0.f).GetSafeNormal());
		Snapshot.Muzzle = Weapon->GetSocketLocation(TEXT("MuzzleSocket"));
		const FVector ToAim = (AimIKRawTargetWorld - Snapshot.Muzzle).GetSafeNormal();
		Snapshot.YawError = FMath::FindDeltaAngleDegrees(Snapshot.Barrel.Rotation().Yaw, ToAim.Rotation().Yaw);
		Snapshot.PitchError = FMath::FindDeltaAngleDegrees(Snapshot.Barrel.Rotation().Pitch, ToAim.Rotation().Pitch);
		Snapshot.bHasMuzzle = true;
	}
	if (WeaponMesh && WeaponMesh->FindSocket(LeftHandGripSocketName))
	{
		Snapshot.Grip = Weapon->GetSocketLocation(LeftHandGripSocketName);
		Snapshot.LeftHand = Mesh->GetSocketLocation(TEXT("hand_l"));
		Snapshot.LeftDistance = FVector::Distance(Snapshot.LeftHand, Snapshot.Grip);
		Snapshot.bHasGrip = true;
	}
	return Snapshot;
}

FString UMetropiaAnimInstance::SaveWeaponAimIKTuning() const
{
	const AMetropiaCharacter* CombatCharacter = MetropiaCharacter.Get();
	if (!CombatCharacter || CombatCharacter->GetEquippedWeaponSocketName().IsNone())
	{
		return FString();
	}
	const FAimIKTuningSnapshot S = MakeAimIKTuningSnapshot(CombatCharacter);
	auto Vec = [](const FVector& V) { return FString::Printf(TEXT("[%.2f, %.2f, %.2f]"), V.X, V.Y, V.Z); };
	const FString Json = FString::Printf(TEXT(
		"{\n"
		"  \"socket\": \"%s\",\n"
		"  \"branch\": %d,\n"
		"  \"saved_at\": \"%s\",\n"
		"  \"note\": \"final = node + tune. ABP 무기별 조준 IK 가지 branch의 Make Weapon Aim Effector / Make Weapon Left Hand Effector에 final을 넣는다.\",\n"
		"  \"node\": {\"reach_scale\": %.3f, \"yaw_offset\": %.2f, \"pitch_offset\": %.2f, \"offset\": %s, \"left_offset\": %s, \"left_elbow\": %s},\n"
		"  \"tune\": {\"reach_scale\": %.3f, \"yaw_offset\": %.2f, \"pitch_offset\": %.2f, \"offset\": %s, \"left_offset\": %s, \"left_elbow\": %s},\n"
		"  \"final\": {\"reach_scale\": %.3f, \"yaw_offset\": %.2f, \"pitch_offset\": %.2f, \"offset\": %s, \"left_offset\": %s, \"left_elbow\": %s},\n"
		"  \"metrics\": {\"muzzle_yaw_error\": %.2f, \"muzzle_pitch_error\": %.2f, \"hand_residual_cm\": %.2f, \"left_hand_to_grip_cm\": %.2f, \"has_muzzle\": %s, \"has_grip\": %s}\n"
		"}\n"),
		*S.Socket.ToString(), S.Branch, *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
		S.NodeReach, S.NodeYaw, S.NodePitch, *Vec(S.NodeOffset), *Vec(S.NodeLeftOffset), *Vec(S.NodeLeftElbow),
		S.TuneReach, S.TuneYaw, S.TunePitch, *Vec(S.TuneOffset), *Vec(S.TuneLeftOffset), *Vec(S.TuneLeftElbow),
		S.NodeReach + S.TuneReach, S.NodeYaw + S.TuneYaw, S.NodePitch + S.TunePitch, *Vec(S.NodeOffset + S.TuneOffset), *Vec(S.NodeLeftOffset + S.TuneLeftOffset), *Vec(S.NodeLeftElbow + S.TuneLeftElbow),
		S.YawError, S.PitchError, S.HandResidual, S.LeftDistance,
		S.bHasMuzzle ? TEXT("true") : TEXT("false"), S.bHasGrip ? TEXT("true") : TEXT("false"));
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AimIKTuning") / (S.Socket.ToString() + TEXT(".json")));
	return FFileHelper::SaveStringToFile(Json, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ? Path : FString();
}

void UMetropiaAnimInstance::DrawWeaponAimIKDebug(const AMetropiaCharacter* CombatCharacter) const
{
#if ENABLE_DRAW_DEBUG
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	UWorld* World = GetWorld();
	if (!Mesh || !World || !GEngine)
	{
		return;
	}
	const FAimIKTuningSnapshot S = MakeAimIKTuningSnapshot(CombatCharacter);
	const FTransform ToWorld = Mesh->GetComponentTransform();
	TArray<FString> Lines;
	Lines.Add(FString::Printf(TEXT("[조준 IK] 무기 소켓 %s -> ABP 가지 %d (0 = IK 없음)   Alpha 오른손 %.2f / 왼손 %.2f%s"),
		*S.Socket.ToString(), S.Branch, WeaponAimIKAlpha, WeaponLeftHandIKAlpha,
		WeaponAimIKAlpha <= 0.f ? TEXT("   <- 조준(우클릭)하거나 콘솔 Metropia.Debug.ForceRangedAim 1") : TEXT("")));

	if (bAimIKValid)
	{
		const FVector Shoulder = ToWorld.TransformPosition(AimIKShoulderCS);
		const FVector Target = ToWorld.TransformPosition(AimIKTargetCS);
		DrawDebugLine(World, Shoulder, Target, FColor::Cyan, false, 0.f, 0, 0.6f);
		DrawDebugSphere(World, AimIKRawTargetWorld, 6.f, 8, FColor::White, false, 0.f, 0, 0.6f);
		DrawDebugSphere(World, Target, 6.f, 8, FColor::Cyan, false, 0.f, 0, 0.6f);
		DrawDebugSphere(World, ToWorld.TransformPosition(DebugEffectorCS), 4.f, 8, FColor::Yellow, false, 0.f, 0, 1.f);
		DrawDebugSphere(World, ToWorld.TransformPosition(AimIKElbowCS), 3.f, 6, FColor::Orange, false, 0.f, 0, 1.f);

		Lines.Add(FString::Printf(TEXT("  오른손 노드 숫자: ReachScale %.2f   YawOffset %.1f   PitchOffset %.1f   Offset (%.1f, %.1f, %.1f)"),
			S.NodeReach, S.NodeYaw, S.NodePitch, S.NodeOffset.X, S.NodeOffset.Y, S.NodeOffset.Z));
		Lines.Add(FString::Printf(TEXT("  임시 조절(Tune): Reach %+.2f   Yaw %+.1f   Pitch %+.1f   Offset (%.1f, %.1f, %.1f)   왼손 Offset (%.1f, %.1f, %.1f)"),
			S.TuneReach, S.TuneYaw, S.TunePitch, S.TuneOffset.X, S.TuneOffset.Y, S.TuneOffset.Z, S.TuneLeftOffset.X, S.TuneLeftOffset.Y, S.TuneLeftOffset.Z));
		Lines.Add(FString::Printf(TEXT("  => 최종값(노드에 넣을 값): ReachScale %.2f   YawOffset %.1f   PitchOffset %.1f   Offset (%.1f, %.1f, %.1f)   왼손 Offset (%.1f, %.1f, %.1f)"),
			S.NodeReach + S.TuneReach, S.NodeYaw + S.TuneYaw, S.NodePitch + S.TunePitch,
			S.NodeOffset.X + S.TuneOffset.X, S.NodeOffset.Y + S.TuneOffset.Y, S.NodeOffset.Z + S.TuneOffset.Z,
			S.NodeLeftOffset.X + S.TuneLeftOffset.X, S.NodeLeftOffset.Y + S.TuneLeftOffset.Y, S.NodeLeftOffset.Z + S.TuneLeftOffset.Z));
		Lines.Add(FString::Printf(TEXT("  손 목표(노랑)까지 남은 거리 %.1fcm   (크면 팔이 닿지 않는 위치 -> ReachScale을 줄인다)"), S.HandResidual));
		if (S.bHasMuzzle)
		{
			DrawDebugLine(World, S.Muzzle, S.Muzzle + S.Barrel * 150.f, FColor::Red, false, 0.f, 0, 0.8f);
			DrawDebugLine(World, S.Muzzle, AimIKRawTargetWorld, FColor::Green, false, 0.f, 0, 0.4f);
			Lines.Add(FString::Printf(TEXT("  총구 방향(빨강) vs 조준점(초록): 좌우 %+.1f도   상하 %+.1f도"), S.YawError, S.PitchError));

			// 반응 배율: 최종값이 바뀐 순간 전후 오차로 잰다(무기가 바뀌면 다시 1부터).
			const float FinalYaw = S.NodeYaw + S.TuneYaw;
			const float FinalPitch = S.NodePitch + S.TunePitch;
			if (!bHasLastAimIKSample || LastAimIKSampleSocket != S.Socket)
			{
				AimIKYawGain = AimIKPitchGain = 1.f;
				bAimIKYawGainMeasured = bAimIKPitchGainMeasured = false;
			}
			else
			{
				// 값이 바뀌면 바뀌기 직전 상태를 기억해 두고, 자세가 따라온 15프레임 뒤에 비교한다(같은 프레임엔 아직 옛 자세다).
				if (AimIKGainPendingFrames == 0 && (FMath::Abs(FinalYaw - LastFinalYaw) > 0.05f || FMath::Abs(FinalPitch - LastFinalPitch) > 0.05f))
				{
					PendingFromYaw = LastFinalYaw;
					PendingFromPitch = LastFinalPitch;
					PendingFromYawError = LastYawError;
					PendingFromPitchError = LastPitchError;
					AimIKGainPendingFrames = 15;
				}
				else if (AimIKGainPendingFrames > 0 && --AimIKGainPendingFrames == 0)
				{
					if (FMath::Abs(FinalYaw - PendingFromYaw) > 0.05f)
					{
						const float Gain = -(S.YawError - PendingFromYawError) / (FinalYaw - PendingFromYaw);
						if (Gain > 0.2f && Gain < 6.f) { AimIKYawGain = Gain; bAimIKYawGainMeasured = true; }
					}
					if (FMath::Abs(FinalPitch - PendingFromPitch) > 0.05f)
					{
						const float Gain = -(S.PitchError - PendingFromPitchError) / (FinalPitch - PendingFromPitch);
						if (Gain > 0.2f && Gain < 6.f) { AimIKPitchGain = Gain; bAimIKPitchGainMeasured = true; }
					}
				}
			}
			bHasLastAimIKSample = true;
			LastAimIKSampleSocket = S.Socket;
			LastFinalYaw = FinalYaw;
			LastFinalPitch = FinalPitch;
			LastYawError = S.YawError;
			LastPitchError = S.PitchError;

			Lines.Add(FString::Printf(TEXT("  추천: YawOffset %.1f   PitchOffset %.1f   (최종값 + 오차 / 반응배율, 배율 좌우 x%.2f%s 상하 x%.2f%s)"),
				FinalYaw + S.YawError / AimIKYawGain, FinalPitch + S.PitchError / AimIKPitchGain,
				AimIKYawGain, bAimIKYawGainMeasured ? TEXT("") : TEXT("(미측정)"),
				AimIKPitchGain, bAimIKPitchGainMeasured ? TEXT("") : TEXT("(미측정)")));
			Lines.Add(TEXT("  (배율은 Tune 값을 한 번 바꾸면 측정된다. 1도 바꾸면 총구가 배율만큼 움직인다)"));
		}
		if (S.bHasGrip)
		{
			DrawDebugSphere(World, S.Grip, 4.f, 8, FColor::Magenta, false, 0.f, 0, 1.f);
			DrawDebugLine(World, S.LeftHand, S.Grip, FColor::Magenta, false, 0.f, 0, 0.4f);
			DrawDebugSphere(World, ToWorld.TransformPosition(AimIKLeftElbowCS), 3.f, 6, FColor::Orange, false, 0.f, 0, 1.f);
			DrawDebugSphere(World, ToWorld.TransformPosition(MakeWeaponLeftHandJointTarget(DebugLeftElbowOffset)), 4.f, 6, FColor::Purple, false, 0.f, 0, 1.f);
			Lines.Add(FString::Printf(TEXT("  왼손 -> 받침(보라) 거리 %.1fcm   받침 소켓(hand_r 공간) (%.1f, %.1f, %.1f)"),
				S.LeftDistance, LeftHandGripInHandR.X, LeftHandGripInHandR.Y, LeftHandGripInHandR.Z));
		}
		else
		{
			Lines.Add(TEXT("  왼손 받침: 무기 메시에 LeftHandGrip 소켓이 없다"));
		}
		Lines.Add(TEXT("  맞으면 콘솔 Metropia.AimIK.Save -> Saved/AimIKTuning/<소켓>.json 저장 -> AI에게 \"AimIK 저장값 반영\" 요청"));
	}

	Lines.Add(TEXT("  월드 표시: 흰 공 = 커서 조준점, 하늘색 = IK 조준점(가까우면 밀어냄), 노랑 = 손 목표, 주황 = 팔꿈치, 보라 = 왼손 받침, 빨강 = 총열, 초록 = 총구->조준점"));
	// 화면 디버그 글은 나중에 넣은 것이 위에 온다. 첫 줄이 위로 오게 거꾸로 넣고, 왼쪽 위 퀘스트 HUD 아래로 내리려고 빈 줄을 먼저 둔다.
	constexpr int32 SpacerLines = 8;
	for (int32 Index = Lines.Num() - 1; Index >= 0; --Index)
	{
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(7310 + Index), 0.f, FColor::Yellow, Lines[Index], false, FVector2D(1.1f, 1.1f));
	}
	for (int32 Index = 0; Index < SpacerLines; ++Index)
	{
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(7300 + Index), 0.f, FColor::Yellow, TEXT(" "), false, FVector2D(1.1f, 1.1f));
	}
#endif
}

FVector UMetropiaAnimInstance::MakeWeaponLeftHandJointTarget(const FVector Offset) const
{
	DebugLeftElbowOffset = Offset;
	if (!bAimIKValid)
	{
		return AimIKLeftElbowCS;
	}
	// 지금 팔꿈치 위치를 그대로 쓰면 애니메이션이 몸에 붙여 둔 팔꿈치가 남아 위에서 볼 때 왼팔(위팔)이 몸에 가려진다.
	// 왼어깨에서 조준 방향 기준 (앞, 바깥, 위)로 떨어진 점을 줘서 팔꿈치를 몸 옆으로 뺀다.
	FVector Local = AimIKLeftElbowPole + Offset;
#if !UE_BUILD_SHIPPING
	Local += MetropiaAimIKTune::ParseVector(CVarMetropiaAimIKTuneLeftElbow.GetValueOnAnyThread());
#endif
	FVector Forward = AimIKTargetCS - AimIKShoulderCS;
	Forward.Z = 0.f;
	Forward = Forward.GetSafeNormal();
	if (Forward.IsNearlyZero())
	{
		return AimIKLeftElbowCS;
	}
	const FVector Outward = FVector::CrossProduct(Forward, FVector::UpVector); // 조준 방향의 왼쪽
	return AimIKLeftShoulderCS + Forward * Local.X + Outward * Local.Y + FVector::UpVector * Local.Z;
}

FVector UMetropiaAnimInstance::MakeWeaponAimEffector(const float ReachScale, const float YawOffset, const float PitchOffset, const FVector Offset) const
{
	// 노드에 들어간 숫자를 디버그 표시용으로 남긴다.
	DebugReachScale = ReachScale;
	DebugYawOffset = YawOffset;
	DebugPitchOffset = PitchOffset;
	DebugEffectorOffset = Offset;
	if (!bAimIKValid)
	{
		return AimIKHandCS + Offset;
	}

	float FinalReach = ReachScale;
	float FinalYaw = YawOffset;
	float FinalPitch = PitchOffset;
	FVector FinalOffset = Offset;
#if !UE_BUILD_SHIPPING
	// 조절용 콘솔 값(맞출 때만 쓴다). 찾은 값은 노드에 옮기고 0으로 되돌린다.
	FinalReach += CVarMetropiaAimIKTuneReach.GetValueOnAnyThread();
	FinalYaw += CVarMetropiaAimIKTuneYaw.GetValueOnAnyThread();
	FinalPitch += CVarMetropiaAimIKTunePitch.GetValueOnAnyThread();
	FinalOffset += MetropiaAimIKTune::ParseVector(CVarMetropiaAimIKTuneOffset.GetValueOnAnyThread());
#endif

	FRotator AimRotation = (AimIKTargetCS - AimIKShoulderCS).Rotation();
	AimRotation.Yaw += FinalYaw;
	AimRotation.Pitch += FinalPitch;
	// 팔 길이는 뼈 길이(위팔 + 아래팔)로 잰다. IK는 뼈 길이를 바꾸지 않으므로 매 프레임 같다.
	// (지난 포즈의 어깨~손 거리로 재면 ReachScale < 1이 매 프레임 곱해져 팔이 끝까지 접히고, 1이어도 이전 자세에 따라 길이가 달라진다.)
	const float ArmLength = FVector::Distance(AimIKElbowCS, AimIKShoulderCS) + FVector::Distance(AimIKHandCS, AimIKElbowCS);
	const float Reach = ArmLength * FinalReach;
	DebugEffectorCS = AimIKShoulderCS + AimRotation.Vector() * Reach + FinalOffset;
	return DebugEffectorCS;
}

FVector UMetropiaAnimInstance::MakeWeaponAimJointTarget(const FVector Offset) const
{
	return AimIKElbowCS + Offset;
}

UMetropiaAnimInstance::UMetropiaAnimInstance()
{
	for (const FName& Socket : WeaponAimIKSockets)
	{
		FMetropiaWeaponAimRigSettings Settings;
		if (Socket == TEXT("Weapon_pistol"))
		{
			// 권총은 조준 애니메이션이 이미 권총을 두 손으로 쥔다. 애니메이션 양손 관계를 유지하고, 스켈레톤 소켓을 맞춘 조준점 높이를 그대로 본다.
			Settings.LeftGripBlend = 0.f;
			Settings.PitchFollow = 1.f;
		}
		WeaponAimRigSettings.Add(Socket, Settings);
	}
}

void UMetropiaAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	APawn* OwnerPawn = TryGetPawnOwner();

	// AMetropiaCharacter일 때만 채워진다. AMeropiaCookingLevelCharacter처럼 전투 캐릭터를
	// 상속하지 않는 폰에서는 null로 남고, 조준/재생속도 값은 아래에서 기본값을 쓴다.
	MetropiaCharacter = Cast<AMetropiaCharacter>(OwnerPawn);

	// 이동 값(속도/방향/낙하)은 전투 캐릭터가 아니어도 계산되어야 하므로 폰에서 바로 가져온다.
	MetropiaCharacterMovementComponent = IsValid(OwnerPawn)
		? Cast<UCharacterMovementComponent>(OwnerPawn->GetMovementComponent())
		: nullptr;
}

void UMetropiaAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	APawn* OwnerPawn = TryGetPawnOwner();

	// NativeInitializeAnimation이 폰 셋업보다 먼저 도는 경우가 있어서, 그때 비어버린 캐시를 여기서 다시 채운다.
	// 이걸 안 하면 캐시가 영구히 null로 남아 매 프레임 아래 에러 경로로 빠지고,
	// MovementAnimationPlayRate가 계속 1.0으로 리셋되어 재생속도 조절이 전혀 먹지 않는다.
	if (IsValid(OwnerPawn))
	{
		if (!IsValid(MetropiaCharacterMovementComponent))
		{
			MetropiaCharacterMovementComponent = Cast<UCharacterMovementComponent>(OwnerPawn->GetMovementComponent());
		}

		if (!MetropiaCharacter.Get())
		{
			MetropiaCharacter = Cast<AMetropiaCharacter>(OwnerPawn);
		}
	}

	if (!IsValid(OwnerPawn) || !IsValid(MetropiaCharacterMovementComponent))
	{
		bIsRangedAiming = false;
		bShouldUseAimPose = false;
		AimPoseBlendAlpha = 0.f;
		AimYawOffset = 0.f;
		AimPitchOffset = 0.f;
		UpperBodyAimRotation = FRotator::ZeroRotator;
		WeaponAimIKIndex = 0;
		WeaponAimIKAlpha = 0.f;
		WeaponLeftHandIKAlpha = 0.f;
		MovementAnimationPlayRate = 1.f;
		MovementDirection = 0.f;
		bIsReloading = false;

		// ABP 에디터 프리뷰처럼 폰이 없는 환경에서도 매 프레임 호출되므로 한 번만 남긴다.
		if (!bLoggedMissingOwnerError)
		{
			bLoggedMissingOwnerError = true;
			UE_LOG(LogAnimation, Warning, TEXT("UMetropiaAnimInstance::NativeUpdateAnimation : OwnerPawn 또는 MovementComponent가 없어 이동/조준 값을 기본값으로 둡니다 (이 경고는 인스턴스당 한 번만 표시)"));
		}
		return;
	}
	bLoggedMissingOwnerError = false;

	GroundSpeed = MetropiaCharacterMovementComponent->Velocity.Length();
	bShouldMove = GroundSpeed > 3.0f;
	bIsFalling = MetropiaCharacterMovementComponent->IsFalling();
	MovementDirection = ComputeMovementDirection(MetropiaCharacterMovementComponent->Velocity, OwnerPawn->GetActorRotation());

	// 조준과 이동 재생속도 배수는 전투 캐릭터에만 있는 개념이다. 그 외 폰은 조준하지 않고
	// 재생속도 배수도 쓰지 않으므로 기본값(비조준 / 1배속)으로 둔다.
	const AMetropiaCharacter* CombatCharacter = MetropiaCharacter.Get();
	bIsRangedAiming = IsValid(CombatCharacter) && CombatCharacter->IsRangedAiming();
	bShouldUseAimPose = IsValid(CombatCharacter) && CombatCharacter->ShouldUseAimPose();
	bIsReloading = IsValid(CombatCharacter) && CombatCharacter->IsCombatReloading();

	// 상체를 몸통보다 더 돌려 총이 즉시 커서를 겨냥하게 하는 각도다. ( KAN-698 )
	// ABP의 Transform (Modify) Bone이 이 값을 스파인 yaw에 적용한다.
	AimYawOffset = IsValid(CombatCharacter) ? CombatCharacter->GetAimYawOffset() : 0.f;

	// 하늘을 보고 쏘는 포즈용 각도. 스킬이 켜고 끈다. ( KAN-720 )
	AimPitchOffset = IsValid(CombatCharacter) ? CombatCharacter->GetAimPitchOffset() : 0.f;

	// 위 두 값을 컴포넌트 공간 회전으로 합친 것. 애님 그래프는 이것만 쓰면 된다. ( KAN-720 QA )
	UpperBodyAimRotation = IsValid(CombatCharacter)
		? CombatCharacter->GetUpperBodyAimRotation()
		: FRotator::ZeroRotator;

	const float DefaultMovementAnimationPlayRate = IsValid(CombatCharacter)
		? CombatCharacter->GetCombatMoveAnimationPlayRate()
		: 1.f;
	MovementAnimationPlayRate = ResolveMovementAnimationPlayRate(
		bIsReloading,
		ReloadLowerBodyAnimationPlayRate,
		DefaultMovementAnimationPlayRate);

	AimPoseBlendAlpha = AdvanceAimPoseBlendAlpha(
		AimPoseBlendAlpha,
		bShouldUseAimPose,
		DeltaSeconds,
		AimPoseBlendInSeconds,
		AimPoseBlendOutSeconds);

	// 죽으면 조준 자세와 상체 회전을 바로 끈다. 사망 애니메이션 위에 상체 비틀기가 얹히면 안 되고,
	// 블렌드 아웃은 게임 시간이라 사망 감속 중에는 끝나지 않는다. ( KAN-978 )
	if (IsValid(CombatCharacter) && IMetropiaCombatInterface::Execute_IsDead(CombatCharacter))
	{
		bIsRangedAiming = false;
		bShouldUseAimPose = false;
		AimPoseBlendAlpha = 0.f;
		AimYawOffset = 0.f;
		AimPitchOffset = 0.f;
		UpperBodyAimRotation = FRotator::ZeroRotator;
	}

	// 마시는 중(State.UsingHealthPotion)에는 몽타주가 상체를 쓰므로 조준 리그를 서서히 뺀다. ( 261104 : 음료 마시기 )
	{
		const UAbilitySystemComponent* ASC = IsValid(CombatCharacter)
			? UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AMetropiaCharacter*>(CombatCharacter))
			: nullptr;
		const bool bUpperBodyAction = ASC && ASC->HasMatchingGameplayTag(FMetropiaGameplayTags::Get().State_UsingHealthPotion);
		const float Target = bUpperBodyAction ? 1.f : 0.f;
		UpperBodyActionAimRigSuppress = UpperBodyActionAimRigBlendSeconds <= 0.f
			? Target
			: FMath::FInterpConstantTo(UpperBodyActionAimRigSuppress, Target, DeltaSeconds, 1.f / UpperBodyActionAimRigBlendSeconds);
	}

	UpdateWeaponAimIK(CombatCharacter);
	UpdateWeaponAimRig(CombatCharacter);

	// 재장전 상태가 바뀌는 순간에만 실제 적용된 값을 남긴다. 재생속도가 안 먹을 때 어느 단계가 끊겼는지 바로 보인다.
	if (bIsReloading != bLoggedReloadState)
	{
		bLoggedReloadState = bIsReloading;
		UE_LOG(LogAnimation, Warning,
			TEXT("[ReloadPlayRate] bIsReloading=%s MovementAnimationPlayRate=%.4f (ReloadKnob=%.4f Default=%.4f GroundSpeed=%.1f) pawn=%s"),
			bIsReloading ? TEXT("TRUE") : TEXT("false"),
			MovementAnimationPlayRate,
			ReloadLowerBodyAnimationPlayRate,
			DefaultMovementAnimationPlayRate,
			GroundSpeed,
			*GetNameSafe(OwnerPawn));
	}
}

void UMetropiaAnimInstance::UpdateWeaponAimRig(const AMetropiaCharacter* CombatCharacter)
{
	AimRigRightAlpha = 0.f;
	AimRigLeftAlpha = 0.f;
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	if (!IsValid(CombatCharacter) || !Mesh)
	{
		return;
	}
	const FName AttachSocket = CombatCharacter->GetEquippedWeaponSocketName();
	const FMetropiaWeaponAimRigSettings* Found = WeaponAimRigSettings.Find(AttachSocket);
	FMetropiaWeaponAimRigSettings Settings = Found ? *Found : FMetropiaWeaponAimRigSettings();
	USkeletalMeshComponent* Weapon = const_cast<AMetropiaCharacter*>(CombatCharacter)->GetWeaponMeshComponent();
	const USkeletalMesh* WeaponMesh = Weapon ? Weapon->GetSkeletalMeshAsset() : nullptr;
	if (AttachSocket.IsNone() || !Settings.bEnable || !WeaponMesh || WeaponAimIKAnimOnlySockets.Contains(AttachSocket))
	{
		return;
	}
#if !UE_BUILD_SHIPPING
	if (CVarMetropiaAimIKOff.GetValueOnGameThread() != 0)
	{
		return;
	}
	Settings.YawOffset += CVarMetropiaAimIKTuneYaw.GetValueOnGameThread();
	Settings.PitchOffset += CVarMetropiaAimIKTunePitch.GetValueOnGameThread();
	Settings.LeftGripOffset += MetropiaAimIKTune::ParseVector(CVarMetropiaAimIKTuneLeft.GetValueOnGameThread());
	Settings.LeftElbowPole += MetropiaAimIKTune::ParseVector(CVarMetropiaAimIKTuneLeftElbow.GetValueOnGameThread());
	Settings.RightElbowPole += MetropiaAimIKTune::ParseVector(CVarMetropiaAimIKTuneRightElbow.GetValueOnGameThread());
	Settings.HandOffset += MetropiaAimIKTune::ParseVector(CVarMetropiaAimRigTuneHand.GetValueOnGameThread());
	if (const float TuneFollow = CVarMetropiaAimRigTunePitchFollow.GetValueOnGameThread(); TuneFollow >= 0.f)
	{
		Settings.PitchFollow = TuneFollow;
	}
	if (const float TuneBlend = CVarMetropiaAimRigTuneGripBlend.GetValueOnGameThread(); TuneBlend >= 0.f)
	{
		Settings.LeftGripBlend = TuneBlend;
	}
#endif

	FVector AimWorld;
	if (!CombatCharacter->GetMouseAimTargetLocation(AimWorld))
	{
		return;
	}
	// 커서가 몸 가까이 오면 수평 거리를 밀어내고, 몸 정면에서 좌우 각도를 제한한다(팔이 벌어지지 않게).
	const FVector Center = CombatCharacter->GetActorLocation();
	const FVector Forward = CombatCharacter->GetActorForwardVector().GetSafeNormal2D();
	{
		FVector Flat = AimWorld - Center;
		Flat.Z = 0.f;
		FVector FlatDir = Flat.IsNearlyZero() ? Forward : Flat.GetSafeNormal();
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(FVector::CrossProduct(Forward, FlatDir).Z, FVector::DotProduct(Forward, FlatDir)));
		FlatDir = Forward.RotateAngleAxis(FMath::Clamp(Yaw, -AimIKMaxYawFromForward, AimIKMaxYawFromForward), FVector::UpVector);
		AimWorld = FVector(Center.X, Center.Y, AimWorld.Z) + FlatDir * FMath::Max(Flat.Size(), AimIKMinTargetDistance);
	}

	// 무기가 바뀌면 오른손(hand_r) 기준 총구·받침 Transform을 다시 계산한다.
	// = 무기 메시 소켓(무기 컴포넌트 공간) x 스켈레톤 부착 소켓(hand_r 기준). 총열 방향 = 무기 원점 -> 총구(수평 성분).
	if (WeaponMesh != CachedRigWeaponMesh.Get() || AttachSocket != CachedRigAttachSocket)
	{
		CachedRigWeaponMesh = WeaponMesh;
		CachedRigAttachSocket = AttachSocket;
		bAimRigHasGrip = false;
		AimRigMuzzleInHand = FTransform::Identity;
		CachedRigGripInHand = FTransform::Identity;
		const USkeleton* BodySkeleton = Mesh->GetSkeletalMeshAsset() ? Mesh->GetSkeletalMeshAsset()->GetSkeleton() : nullptr;
		const USkeletalMeshSocket* AttachSocketObject = BodySkeleton ? BodySkeleton->FindSocket(AttachSocket) : nullptr;
		const FTransform AttachInHand = AttachSocketObject ? AttachSocketObject->GetSocketLocalTransform() : FTransform::Identity;
		const FReferenceSkeleton& WeaponRef = WeaponMesh->GetRefSkeleton();
		auto SocketInWeapon = [&WeaponRef](const USkeletalMeshSocket* Socket)
		{
			const int32 Bone = WeaponRef.FindBoneIndex(Socket->BoneName);
			const FTransform BoneCS = Bone != INDEX_NONE ? FAnimationRuntime::GetComponentSpaceTransformRefPose(WeaponRef, Bone) : FTransform::Identity;
			return Socket->GetSocketLocalTransform() * BoneCS;
		};
		if (const USkeletalMeshSocket* MuzzleSocket = WeaponMesh->FindSocket(TEXT("MuzzleSocket")))
		{
			const FVector MuzzlePos = SocketInWeapon(MuzzleSocket).GetLocation();
			const FVector Barrel = FVector(MuzzlePos.X, MuzzlePos.Y, 0.f).GetSafeNormal();
			const FQuat BarrelRotation = FRotationMatrix::MakeFromXZ(Barrel.IsNearlyZero() ? FVector::ForwardVector : Barrel, FVector::UpVector).ToQuat();
			AimRigMuzzleInHand = FTransform(BarrelRotation, MuzzlePos) * AttachInHand;
		}
		if (const USkeletalMeshSocket* GripSocket = WeaponMesh->FindSocket(LeftHandGripSocketName))
		{
			CachedRigGripInHand = FTransform(SocketInWeapon(GripSocket).GetLocation()) * AttachInHand;
			bAimRigHasGrip = true;
		}
	}

	// 조준점: 레이저·탄과 같은 점(곡선 조준점)을 본다. 다른 점을 보면 총열과 레이저가 갈라져 레이저가 숨겨진다.
	// PitchFollow 0이면 그 점의 높이를 총구 높이로 바꿔 수평으로 쏜다. 좌우·상하 미세 보정은 총구를 중심으로 돌린다.
	const FVector MuzzleWorld = Weapon->DoesSocketExist(TEXT("MuzzleSocket")) ? Weapon->GetSocketLocation(TEXT("MuzzleSocket")) : Weapon->GetComponentLocation();
	FVector CurvedTarget;
	if (CombatCharacter->GetCurvedMuzzleAimLocation(MuzzleWorld, CurvedTarget))
	{
		AimWorld = CurvedTarget;
	}
	FVector TargetWorld = AimWorld;
	TargetWorld.Z = FMath::Lerp(MuzzleWorld.Z, AimWorld.Z, Settings.PitchFollow);
	AimIKRawTargetWorld = TargetWorld; // 오차 측정 기준(보정 전 목표). 보정값으로 이 오차를 0에 맞춘다.
	{
		const FVector ToTarget = TargetWorld - MuzzleWorld;
		FRotator Direction = ToTarget.Rotation();
		Direction.Yaw += Settings.YawOffset;
		Direction.Pitch += Settings.PitchOffset;
		TargetWorld = MuzzleWorld + Direction.Vector() * FMath::Max(ToTarget.Size(), 100.f);
	}

	const FTransform ToWorld = Mesh->GetComponentTransform();
	// 팔 목표만 보간한다. 몸은 탁 돌아도, 팔·총은 짧게 따라붙어 레이저(총열 방향)가 한 프레임에 튀지 않는다. ( 261027 : KAN-1086 )
	const FVector RawAimRigTarget = ToWorld.InverseTransformPosition(TargetWorld);
	if (AimRigTargetInterpSpeed <= 0.f || SmoothedAimRigTargetFrame + 1 < GFrameCounter)
	{
		SmoothedAimRigTarget = RawAimRigTarget;
	}
	else if (SmoothedAimRigTargetFrame != GFrameCounter)
	{
		const UWorld* World = GetWorld();
		SmoothedAimRigTarget = FMath::VInterpTo(SmoothedAimRigTarget, RawAimRigTarget, World ? World->GetDeltaSeconds() : 0.f, AimRigTargetInterpSpeed);
	}
	SmoothedAimRigTargetFrame = GFrameCounter;
	AimRigTarget = SmoothedAimRigTarget;

	// 팔꿈치 방향 보정: 리그가 애니메이션 팔꿈치에 이 값을 더한 점을 본다. 조준 방향 기준 (앞, 바깥, 위) -> 컴포넌트 공간.
	// 아주 작은 기본 보정(아래로 1cm)을 둬서 팔이 다 펴질 때 굽는 방향이 뒤집히지 않게 한다.
	const FVector AimForward = (AimWorld - Center).GetSafeNormal2D();
	const FVector AimRight = FVector::CrossProduct(FVector::UpVector, AimForward);
	const FVector RightPoleWorld = AimForward * Settings.RightElbowPole.X + AimRight * Settings.RightElbowPole.Y + FVector::UpVector * (Settings.RightElbowPole.Z - 1.f);
	const FVector LeftPoleWorld = AimForward * Settings.LeftElbowPole.X - AimRight * Settings.LeftElbowPole.Y + FVector::UpVector * (Settings.LeftElbowPole.Z - 1.f);
	AimRigRightPole = ToWorld.InverseTransformVector(RightPoleWorld);
	AimRigHandOffset = ToWorld.InverseTransformVector(AimForward * Settings.HandOffset.X + AimRight * Settings.HandOffset.Y + FVector::UpVector * Settings.HandOffset.Z);
	AimRigLeftPole = ToWorld.InverseTransformVector(LeftPoleWorld);

	// 받침 위치(+미세 보정)만 쓴다. 왼손 회전은 리그가 애니메이션의 양손 관계에서 가져온다.
	AimRigLeftGripInHand = CachedRigGripInHand;
	AimRigLeftGripInHand.AddToTranslation(Settings.LeftGripOffset);
	AimRigLeftGripBlend = bAimRigHasGrip ? Settings.LeftGripBlend : 0.f;
	// 평소에는 IdleAimRigAlpha, 조준 포즈가 켜질수록 최대 세기. 사망·구르기 중에는 팔을 당기지 않는다. ( 261029 )
	const bool bSuppressAimRig = IMetropiaCombatInterface::Execute_IsDead(CombatCharacter) || CombatCharacter->IsRollingVisually();
	// 마시는 중에는 UpperBodyActionAimRigSuppress만큼 뺀다(1이면 완전히 끔). ( 261104 : 음료 마시기 )
	const float AimRigBlend = bSuppressAimRig ? 0.f
		: FMath::Lerp(IdleAimRigAlpha, 1.f, AimPoseBlendAlpha) * (1.f - UpperBodyActionAimRigSuppress);
	AimRigRightAlpha = AimRigBlend * Settings.RightAlpha;
	AimRigLeftAlpha = AimRigBlend * Settings.LeftAlpha;

#if ENABLE_DRAW_DEBUG
	if (CVarMetropiaDebugAimIK.GetValueOnGameThread() != 0)
	{
		if (UWorld* World = GetWorld())
		{
			DrawDebugSphere(World, TargetWorld, 6.f, 8, FColor::Cyan, false, 0.f, 0, 0.6f);
			DrawDebugLine(World, MuzzleWorld, TargetWorld, FColor::Cyan, false, 0.f, 0, 0.4f);
			DrawDebugSphere(World, Mesh->GetSocketLocation(AimIKLowerArmBone) + RightPoleWorld, 4.f, 6, FColor::Orange, false, 0.f, 0, 1.f);
			DrawDebugSphere(World, Mesh->GetSocketLocation(AimIKLeftLowerArmBone) + LeftPoleWorld, 4.f, 6, FColor::Purple, false, 0.f, 0, 1.f);
		}
		if (GEngine)
		{
			// 화면 글: 지금 무기 설정(Class Defaults) + 임시 조절(콘솔)이 더해진 최종값과 오차.
			const FAimIKTuningSnapshot Snap = MakeAimIKTuningSnapshot(CombatCharacter);
			const FVector Grip = bAimRigHasGrip ? Weapon->GetSocketLocation(LeftHandGripSocketName) : FVector::ZeroVector;
			const float LeftToGrip = bAimRigHasGrip ? FVector::Distance(Mesh->GetSocketLocation(TEXT("hand_l")), Grip) : -1.f;
			TArray<FString> Lines;
			Lines.Add(FString::Printf(TEXT("[조준 리그] 무기 소켓 %s   Class Defaults 줄: %s   세기 오른팔 %.2f / 왼팔 %.2f"),
				*AttachSocket.ToString(), Found ? TEXT("있음") : TEXT("없음(기본값 사용)"), AimRigRightAlpha, AimRigLeftAlpha));
			Lines.Add(FString::Printf(TEXT("  최종값(설정+콘솔): PitchFollow %.2f   HandOffset (%.0f, %.0f, %.0f)   Yaw %.1f  Pitch %.1f"),
				Settings.PitchFollow, Settings.HandOffset.X, Settings.HandOffset.Y, Settings.HandOffset.Z, Settings.YawOffset, Settings.PitchOffset));
			Lines.Add(FString::Printf(TEXT("  왼손: GripBlend %.2f   LeftGripOffset (%.0f, %.0f, %.0f)   팔꿈치 오른 (%.0f, %.0f, %.0f) 왼 (%.0f, %.0f, %.0f)"),
				Settings.LeftGripBlend, Settings.LeftGripOffset.X, Settings.LeftGripOffset.Y, Settings.LeftGripOffset.Z,
				Settings.RightElbowPole.X, Settings.RightElbowPole.Y, Settings.RightElbowPole.Z, Settings.LeftElbowPole.X, Settings.LeftElbowPole.Y, Settings.LeftElbowPole.Z));
			Lines.Add(FString::Printf(TEXT("  총구 오차 좌우 %+.1f도 / 상하 %+.1f도 (0 근처면 OK)   왼손-받침 소켓 %s"),
				Snap.YawError, Snap.PitchError, LeftToGrip >= 0.f ? *FString::Printf(TEXT("%.1fcm"), LeftToGrip) : TEXT("소켓 없음")));
			Lines.Add(TEXT("  하늘색 = 총이 겨누는 점, 주황/보라 공 = 오른/왼 팔꿈치가 향하는 점.  콘솔 Metropia.AimIK.Off 1 = 리그 끄고 비교"));
			constexpr int32 SpacerLines = 8;
			for (int32 Index = Lines.Num() - 1; Index >= 0; --Index)
			{
				GEngine->AddOnScreenDebugMessage(static_cast<uint64>(7350 + Index), 0.f, FColor::Cyan, Lines[Index], false, FVector2D(1.1f, 1.1f));
			}
			for (int32 Index = 0; Index < SpacerLines; ++Index)
			{
				GEngine->AddOnScreenDebugMessage(static_cast<uint64>(7340 + Index), 0.f, FColor::Cyan, TEXT(" "), false, FVector2D(1.1f, 1.1f));
			}
		}
	}
#endif
}
