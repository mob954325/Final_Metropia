#include "MetropiaRetargetTestAnimInstance.h"

#include "AnimNodes/AnimNode_RetargetPoseFromMesh.h"
#include "Animation/AnimInstanceProxy.h"
#include "Components/SkeletalMeshComponent.h"
#include "Retargeter/IKRetargeter.h"
#include "Retargeter/IKRetargetProcessor.h"

struct FMetropiaRetargetTestAnimInstanceProxy : FAnimInstanceProxy
{
	explicit FMetropiaRetargetTestAnimInstanceProxy(UAnimInstance* Instance)
		: FAnimInstanceProxy(Instance)
	{
		RetargetNode.RetargetFrom = ERetargetSourceMode::CustomSkeletalMeshComponent;
	}

	virtual FAnimNode_Base* GetCustomRootNode() override { return &RetargetNode; }

	virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override { OutNodes.Add(&RetargetNode); }

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override
	{
		const auto* Instance = CastChecked<UMetropiaRetargetTestAnimInstance>(InAnimInstance);

		// 노드의 PreUpdate(원본 포즈 복사)가 Super 안에서 돌기 때문에 설정을 먼저 넣는다.
		RetargetNode.IKRetargeterAsset = Instance->IKRetargeter;
		RetargetNode.SourceMeshComponent = Instance->SourceMeshComponent;

		if (LastReinitializeSerial != Instance->ReinitializeSerial)
		{
			LastReinitializeSerial = Instance->ReinitializeSerial;
			if (FIKRetargetProcessor* Processor = RetargetNode.GetRetargetProcessor())
			{
				Processor->SetNeedsInitialized();
			}
		}

		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	}

	virtual void PostEvaluate(UAnimInstance* InAnimInstance) override
	{
		FAnimInstanceProxy::PostEvaluate(InAnimInstance);
		const FIKRetargetProcessor* Processor = RetargetNode.GetRetargetProcessor();
		CastChecked<UMetropiaRetargetTestAnimInstance>(InAnimInstance)->bRetargeterReady = Processor && Processor->IsInitialized();
	}

private:
	FAnimNode_RetargetPoseFromMesh RetargetNode;
	int32 LastReinitializeSerial = 0;
};

void UMetropiaRetargetTestAnimInstance::SetRetargetSource(UIKRetargeter* InRetargeter, USkeletalMeshComponent* InSourceMesh)
{
	IKRetargeter = InRetargeter;
	SourceMeshComponent = InSourceMesh;
	RequestReinitialize();
}

void UMetropiaRetargetTestAnimInstance::RequestReinitialize()
{
	++ReinitializeSerial;
}

FAnimInstanceProxy* UMetropiaRetargetTestAnimInstance::CreateAnimInstanceProxy()
{
	return new FMetropiaRetargetTestAnimInstanceProxy(this);
}

void UMetropiaRetargetTestAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FMetropiaRetargetTestAnimInstanceProxy*>(InProxy);
}
