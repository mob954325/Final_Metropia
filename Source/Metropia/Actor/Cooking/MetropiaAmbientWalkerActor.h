/*
* [261029] 걷기 애님 후보 배열(WalkAnimations) 추가. 켜질 때마다 하나를 골라 그 걷기가 끝날 때까지 바꾸지 않는다
* @date 2026-10-29
*/

/*
* [261027] 개찰구 배경 손님용 가벼운 워커 액터 추가
* [261027] 블루프린트로 상속할 수 있게 열고, 켜질 때마다 호출되는 OnWalkerActivated 이벤트와 외곽선 컴포넌트 추가
*          외형(메시/머티리얼/옷 랜덤)은 매니저가 복사하지 않고 워커 BP가 정한다
* [261027] 손님 캐릭터와 같은 규칙으로 Crowd_Cap 모자를 hat_Socket에 붙이고 HatSpawnChance 확률로 켜질 때마다 보이거나 숨김
* [261027] 워커가 Detour Crowd 에이전트를 겸하도록 ACharacter로 바꾸고 SetNavDriven/PlaceAtFeet/SetWalkSpeed 추가
*          (별도 에이전트 폰과 AttachToAgent/DetachFromAgent는 없앰)
* [261027] 이전 구조의 BP가 저장해 둔 WalkerMesh 값이 빈 컴포넌트를 가리켜 애니메이션/모자/외곽선이 엉뚱한 메시에 적용되던 문제 수정
*          (애님·모자·외곽선은 GetMesh() 기준으로 동작하고 WalkerMesh는 PostInitializeComponents에서 GetMesh()로 되돌림)
* @date 2026-10-27
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MetropiaAmbientWalkerActor.generated.h"

class UAnimSequenceBase;
class USkeletalMeshComponent;

/**
 * @brief 개찰구 앞을 걸어 다니는 배경 손님
 * @details 위젯과 틱이 없는 가벼운 캐릭터다. AMetropiaAmbientCrowdActor가 켜고 끄며 두 가지 방식으로 움직인다.
 *			- Detour Crowd 모드(SetNavDriven(true)): AMetropiaAmbientAgentController가 네비메시 위를 걷게 하고 같은 Crowd 에이전트끼리 서로 피한다.
 *			- 스플라인 모드: 매니저가 PlaceAtFeet로 직접 옮긴다. CharacterMovement는 꺼 둔다.
 *			캡슐은 월드(벽·바닥)만 막고 Pawn과 Visibility 응답을 무시한다. 그래서 플레이어와 실제 손님을 밀지 않고
 *			클릭/호버 트레이스에도 걸리지 않으며, Crowd 모드가 아닐 때는 충돌 자체가 꺼져 있다.
 *			블루프린트로 상속해 메시(CharacterMesh0)의 메시/머티리얼/상대 위치·회전, 모자, 외곽선, 애니메이션을 정하고,
 *			옷 색 랜덤 같은 외형 로직은 OnWalkerActivated(또는 BeginPlay)에 둔다.
 */
UCLASS(Blueprintable)
class METROPIA_API AMetropiaAmbientWalkerActor : public ACharacter
{
	GENERATED_BODY()

public:
	AMetropiaAmbientWalkerActor();

	// 걷는 몸체. ACharacter의 기본 메시(CharacterMesh0)를 가리키는 편의 변수이며 PostInitializeComponents에서 항상 GetMesh()로 맞춘다.
	// 메시와 머티리얼, 캡슐 기준 상대 위치/회전은
	// BP 컴포넌트 패널에서 CharacterMesh0에 지정한다. 발이 캡슐 바닥에 오도록 상대 Z는 캡슐 반높이만큼 내려 둔다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USkeletalMeshComponent> WalkerMesh;

	// 손님 BP의 Character_Outline에 해당하는 외곽선 메시. WalkerMesh를 따라 움직이며 BP에서 외곽선 머티리얼을 지정한다.
	// 메시를 비워 두면 BeginPlay에서 WalkerMesh의 메시를 복사한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USkeletalMeshComponent> WalkerOutline;

	// 대기/걷기 애니메이션. 기본값은 손님 캐릭터의 기본 애님과 같고, BP 기본값에서 Customer_S_* 등으로 바꿀 수 있다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|AmbientCrowd|Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|AmbientCrowd|Animation")
	TObjectPtr<UAnimSequenceBase> MoveAnimation;

	// 걷기 애님 후보. 켜질 때마다 비어 있지 않은 항목 중 하나를 골라 사라질 때까지 그 걷기만 쓴다(중간에 바뀌지 않는다).
	// 비어 있으면 MoveAnimation을 쓴다. 에셋은 BP 기본값에서 지정한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|AmbientCrowd|Animation")
	TArray<TObjectPtr<UAnimSequenceBase>> WalkAnimations;

	// 이번 활성화에서 쓰는 걷기 애님. WalkAnimations에서 고른 것이며 후보가 없으면 MoveAnimation이다.
	UFUNCTION(BlueprintPure, Category="Cooking|AmbientCrowd|Animation")
	UAnimSequenceBase* GetActiveMoveAnimation() const;

	// 모자를 쓰고 나올 확률. 켜질 때마다 다시 뽑는다. 0이면 항상 맨머리, 1이면 항상 착용한다.
	// 모자 컴포넌트를 달지 않은 BP는 영향받지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|AmbientCrowd|Hat",
		meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float HatSpawnChance = 1.f;

	// 모자를 붙일 WalkerMesh의 소켓 이름
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|AmbientCrowd|Hat")
	FName HatSocketName = FName(TEXT("hat_Socket"));

	// 이 이름의 메시 에셋을 쓰는 스켈레탈 메시 컴포넌트를 모자로 본다. 부모도 같은 메시인 컴포넌트(모자 외곽선)는 모자를 따라간다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Cooking|AmbientCrowd|Hat")
	FName HatMeshName = FName(TEXT("Crowd_Cap"));

	// 지금 모자를 쓰고 있는지. 모자 컴포넌트가 없으면 항상 false다. OnWalkerActivated 안에서 모자 색 처리를 건너뛸 때 쓴다.
	UFUNCTION(BlueprintPure, Category="Cooking|AmbientCrowd|Hat")
	bool IsWearingHat() const { return bWearingHat; }

	// 매니저가 이 워커를 걷게 만들 때마다(풀에서 다시 꺼낼 때 포함) 호출된다. 모자는 이 이벤트 전에 정해진다.
	// 옷 색 랜덤 같은 로직을 여기에 두면 한 바퀴 돌 때마다 새 외형이 된다. BeginPlay에 두면 워커마다 한 번만 정해진다.
	UFUNCTION(BlueprintImplementableEvent, Category="Cooking|AmbientCrowd")
	void OnWalkerActivated();

	// 보임/숨김. 켤 때 OnWalkerActivated를 호출한다. 풀에 돌려보낸 워커는 숨기고 재사용할 때 다시 보인다.
	// 끄면 Detour Crowd 이동도 함께 멈춘다.
	void SetActive(bool bInActive);
	bool IsActive() const { return bActive; }

	// 켜진 횟수. 재사용될 때마다 늘어난다.
	int32 GetActivationCount() const { return ActivationCount; }

	// 발이 FootLocation에 오도록 캡슐을 옮긴다(순간이동). 캡슐 중심은 발에서 GetFootOffsetZ만큼 위다.
	void PlaceAtFeet(const FVector& FootLocation, const FRotator& Rotation);

	// 캡슐 중심에서 발까지의 거리(cm)
	float GetFootOffsetZ() const;

	// 걷는 속도(cm/s)를 지정한다. Detour Crowd 모드에서 쓴다.
	void SetWalkSpeed(float Speed);

	// Detour Crowd 모드를 켜고 끈다. 켜면 캡슐 충돌과 CharacterMovement를 살리고 Crowd 에이전트로 참여한다.
	// 끄면 이동을 멈추고 CharacterMovement와 충돌을 끄며 다른 에이전트가 이 워커를 신경 쓰지 않게 한다.
	void SetNavDriven(bool bInNavDriven);
	bool IsNavDriven() const { return bNavDriven; }

	USkeletalMeshComponent* GetWalkerMesh() const { return GetMesh(); }
	USkeletalMeshComponent* GetWalkerOutline() const { return WalkerOutline; }

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void Destroyed() override;

private:
	// 자동화 테스트에서 모자 탐색과 확률 적용, 컴포넌트 초기화에 접근한다.
	friend class FMetropiaAmbientWalkerHatTest;
	friend class FMetropiaAmbientWalkerStaleMeshTest;

	// WalkerMesh 편의 변수를 실제 캐릭터 메시(GetMesh())로 맞춘다.
	void RebindBodyMesh();

	// WalkAnimations에서 이번 활성화의 걷기 애님을 고른다. 후보가 없으면 비운다.
	void PickWalkAnimation();

	// 걷기 상태를 애님 인스턴스에 전달한다. 상태는 인스턴스가 보관하므로 한 번 전달하면 계속 걷는다.
	void RefreshAnimation();

	// 이 워커의 Crowd 시뮬레이션 참여 여부를 정한다. Crowd 컴포넌트가 없으면 아무것도 하지 않는다.
	void SetCrowdSimulationEnabled(bool bEnabled);

	// 모자 컴포넌트를 찾아 HatComponents에 모은다. 손님 캐릭터와 같은 규칙이다.
	void CollectHatComponents();
	// 모은 모자를 WalkerMesh의 HatSocketName 소켓에 붙인다. 소켓이 없으면 경고만 남긴다.
	void AttachHatComponents();
	// HatSpawnChance로 모자를 쓸지 뽑아 모자(와 하위 외곽선)를 보이거나 숨긴다. 풀 재사용에서 다시 뽑을 수 있도록 파괴하지 않는다.
	void RollHat();

	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> HatComponents;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> ActiveWalkAnimation;

	int32 ActivationCount = 0;
	bool bActive = false;
	bool bWearingHat = false;
	bool bNavDriven = false;
};
