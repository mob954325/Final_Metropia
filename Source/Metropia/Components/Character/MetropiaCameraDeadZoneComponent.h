/*
* [260918] KAN-723 전투 카메라 데드존 신규 작성
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaCameraDeadZoneComponent.generated.h"

class USpringArmComponent;

/**
 * @brief 캐릭터가 조금 움직이는 동안은 카메라를 붙들어 두고, 멀어지면 천천히 따라가게 하는 컴포넌트
 * @details
 *		지금 카메라는 스프링암이 캐릭터에 붙어 있어 캐릭터 위치를 그대로 따라간다.
 *		즉 캐릭터가 1cm 움직이면 화면도 1cm 움직인다. 전투 중 잔걸음이 많은 게임에서는
 *		화면이 계속 흔들리는 것처럼 느껴진다.
 *
 *		이 컴포넌트는 **앵커**를 하나 들고 있다. 카메라는 캐릭터가 아니라 앵커를 본다.
 *
 *		- 캐릭터가 앵커 주변 **데드존 사각형 안**에 있으면 앵커는 그대로 있다 → 화면이 안 움직인다
 *		- 데드존을 벗어나면 앵커가 경계까지 끌려간다 → 화면이 따라간다
 *		- 그 끌려감을 보간해서 **캐릭터보다 늦게** 도착하게 한다 (FollowSpeed)
 *
 *		데드존은 월드 XY가 아니라 **화면 기준**으로 잰다. 아이소메트릭이라 월드 축과 화면 축이
 *		어긋나 있어서, 월드 XY로 재면 기획이 말하는 "좌우 N / 상하 M"과 화면에서 보이는 것이 다르다.
 *		축은 스프링암의 월드 회전에서 뽑는다.
 *
 *		높이(Z)는 건드리지 않는다. 점프·낙하까지 늦게 따라가면 착지 순간 화면이 미끄러져 보인다.
 *		데드존은 바닥 평면에서만 일한다.
 *
 * @note	이 컴포넌트는 스프링암에 직접 쓰지 않는다. 월드 오프셋을 계산해서 돌려줄 뿐이다.
 *			TargetOffset은 조준 카메라 밀기(AMetropiaCharacter::UpdateRangedAimCameraOffset)가
 *			이미 매 프레임 덮어쓰고 있어서, 여기서도 쓰면 둘이 서로를 지운다.
 *			합치는 일은 캐릭터 쪽에서 한 곳에 모아 한다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaCameraDeadZoneComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaCameraDeadZoneComponent();

	/**
	 * 이번 프레임의 카메라 월드 오프셋(앵커 - 캐릭터)을 구한다. 앵커 상태를 갱신하는 부수효과가 있다.
	 * 꺼져 있거나 스프링암을 못 찾으면 영벡터를 돌려준다. 그 경우 카메라는 지금처럼 캐릭터를 그대로 따라간다.
	 */
	FVector UpdateAndGetCameraWorldOffset(float DeltaTime);

	// 순간이동·리스폰처럼 화면이 따라갈 이유가 없는 이동 뒤에 부른다. 앵커를 캐릭터 위치로 즉시 맞춘다.
	UFUNCTION(BlueprintCallable, Category="Camera|DeadZone")
	void SnapAnchorToOwner();

	/**
	 * 데드존 사각형을 벗어난 양을 구하는 순수 함수. 월드 없이 테스트하려고 분리했다.
	 *
	 * @param Delta			앵커에서 캐릭터로 가는 벡터. X는 화면 가로, Y는 화면 세로다.
	 * @param HalfExtent	데드존 반폭/반높이. 음수는 0으로 막는다.
	 * @return				앵커가 움직여야 하는 양. 데드존 안이면 영벡터다.
	 */
	static FVector2D ComputeDeadZoneOverflow(const FVector2D& Delta, const FVector2D& HalfExtent);

	/**
	 * 스프링암 회전에서 화면 가로/세로에 대응하는 바닥 평면 축을 뽑는다. 순수 함수.
	 *
	 * 화면 세로는 카메라 정면을 바닥에 눕힌 것이다. 카메라가 거의 수직으로 내려다보면
	 * 그 투영이 0에 가까워져 축을 만들 수 없는데, 그때는 실패를 돌려준다(데드존을 끈다).
	 * 억지로 축을 만들면 캐릭터가 조금만 움직여도 화면이 홱 돈다.
	 */
	static bool ComputeScreenPlaneAxes(const FRotator& SpringArmWorldRotation, FVector& OutRight, FVector& OutUp);

	// 데드존을 끈다. 끄면 카메라가 지금처럼 캐릭터를 그대로 따라간다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|DeadZone")
	bool bEnableDeadZone = true;

	// 데드존 반폭(화면 가로, cm). 캐릭터는 앵커 좌우로 이만큼까지 움직여도 화면이 안 움직인다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|DeadZone", meta=(ClampMin="0"))
	float DeadZoneHalfWidth = 120.f;

	// 데드존 반높이(화면 세로, cm). 아이소메트릭이라 세로는 화면에서 더 짧게 보이므로 가로보다 작게 잡는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|DeadZone", meta=(ClampMin="0"))
	float DeadZoneHalfHeight = 80.f;

	// 앵커가 캐릭터를 따라가는 속도(FInterpTo 기준). 낮을수록 화면이 늦게 따라온다. 0이면 즉시 붙는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|DeadZone", meta=(ClampMin="0"))
	float FollowSpeed = 4.f;

	/**
	 * 앵커가 캐릭터로부터 벌어질 수 있는 최대 거리(cm). 0이면 제한하지 않는다.
	 *
	 * 필요한 이유: 캐릭터가 계속 달리면 데드존 경계가 목표인데 보간이 못 따라가 거리가 계속 벌어진다.
	 * 그대로 두면 달리는 동안 캐릭터가 화면 가장자리로 밀려난다. 이 값이 그 상한이다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera|DeadZone", meta=(ClampMin="0"))
	float MaxAnchorDistance = 260.f;

protected:
	virtual void BeginPlay() override;

private:
	// 카메라에 물린 스프링암. 캐릭터의 조준 카메라 코드와 같은 방식으로 찾는다.
	USpringArmComponent* FindSpringArm();

	TWeakObjectPtr<USpringArmComponent> CachedSpringArm;

	// 카메라가 실제로 보고 있는 지점. 캐릭터가 아니라 이것이 화면의 중심이다.
	FVector AnchorLocation = FVector::ZeroVector;
	bool bHasAnchor = false;
};
