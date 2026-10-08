/*
* [261001] 탈것 안에서 KawaiiPhysics가 탈것 이동량을 무시하게 하는 트리거 컴포넌트 추가
*/

/**
 * @class : 내부에 트리거 박스를 만들고, 안에 들어온 캐릭터의 KawaiiPhysics가 이동량을 무시하게 하는 컴포넌트
 * @details :
 * 		열차처럼 캐릭터를 태우고 움직이는 BP 액터에 붙인다. 이 컴포넌트 위치가 박스 중심이다.
 * 		캐릭터 캡슐이 들어오면 UMetropiaAnimInstance::KawaiiSkelCompMoveScale을 (0,0,0)으로 만든다.
 * 		ABP의 KawaiiPhysics 노드에서 Skel Comp Move Scale 핀을 그 값에 연결해야 실제로 적용된다.
 * @date 2026-10-01
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "MetropiaKawaiiMoveIgnoreVolumeComponent.generated.h"

class ACharacter;
class UBoxComponent;
class UMetropiaAnimInstance;
class UPrimitiveComponent;
struct FHitResult;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaKawaiiMoveIgnoreVolumeComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UMetropiaKawaiiMoveIgnoreVolumeComponent();

	virtual void OnRegister() override;
	virtual void OnUnregister() override;

protected:
	virtual void BeginPlay() override;

private:
	void CreateTriggerBox();
	void EnterCharacter(ACharacter* Character);
	void LeaveCharacter(ACharacter* Character);
	void LeaveAllCharacters();

	static UMetropiaAnimInstance* FindMetropiaAnimInstance(const ACharacter* Character);

	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// 트리거 박스의 절반 크기(cm).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Kawaii Move Ignore", meta=(AllowPrivateAccess="true"))
	FVector TriggerBoxExtent = FVector(200.f, 200.f, 100.f);

	// 등록될 때마다 새로 만들고 해제될 때 지우므로 저장하지 않는다.
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> TriggerBox = nullptr;

	// 요청을 보낸 캐릭터. 같은 캐릭터에 두 번 보내거나, 나가기 전에 컴포넌트가 사라져 요청이 남는 것을 막는다.
	TArray<TWeakObjectPtr<ACharacter>> InsideCharacters;
};
