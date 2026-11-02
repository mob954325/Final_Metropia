/*
* [261030] 손님 리타게팅 테스트용: IK Retargeter 에셋을 런타임에 돌리는 애님 인스턴스
* @date 2026-10-30
*/

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MetropiaRetargetTestAnimInstance.generated.h"

class UIKRetargeter;
class USkeletalMeshComponent;
struct FMetropiaRetargetTestAnimInstanceProxy;

// 다른 스켈레탈 메시 컴포넌트의 포즈를 IK Retargeter 에셋으로 리타게팅해 출력한다(애님 BP의 Retarget Pose From Mesh 노드와 같다).
// 애님 BP 없이 쓰려고 노드를 프록시에 직접 올렸다. 개발용 테스트 전용이다.
UCLASS()
class METROPIA_API UMetropiaRetargetTestAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	// 리타게터와 원본 메시 컴포넌트를 지정한다. 원본은 이 인스턴스보다 먼저 틱해야 한다.
	void SetRetargetSource(UIKRetargeter* InRetargeter, USkeletalMeshComponent* InSourceMesh);

	// 리타게터 에셋을 고친 뒤 처음부터 다시 초기화한다(PIE를 끄지 않고 결과를 다시 본다).
	void RequestReinitialize();

	// 마지막 평가에서 리타게터 프로세서가 초기화되어 있었는지. false면 소스/타깃 IK Rig와 메시가 맞지 않는 것이다.
	bool IsRetargeterReady() const { return bRetargeterReady; }

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	friend struct FMetropiaRetargetTestAnimInstanceProxy;

	UPROPERTY(Transient)
	TObjectPtr<UIKRetargeter> IKRetargeter;

	UPROPERTY(Transient)
	TWeakObjectPtr<USkeletalMeshComponent> SourceMeshComponent;

	int32 ReinitializeSerial = 0;
	bool bRetargeterReady = false;
};
