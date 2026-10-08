#include "MetropiaWorldMinimapComponent.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Actor.h"

// Sets default values for this component's properties
UMetropiaWorldMinimapComponent::UMetropiaWorldMinimapComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// @Briefs : 미니맵 캡쳐 위치를 캐릭터 위쪽으로 띄우기 위한 기본 서브오브젝트입니다.
	CaptureSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CaptureSpringArm"));
	CaptureSpringArm->TargetArmLength = 1000.f;
	CaptureSpringArm->SetRelativeRotation(FRotator(-90.f, 45.f, 0.f));
	
	// @Briefs : BP 에디터에서 확인할 수 있게 생성자에서 생성하는 캡쳐 컴포넌트입니다.
	SceneCaptureComponent = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCaptureComponent2D"));
}

void UMetropiaWorldMinimapComponent::OnRegister()
{
	Super::OnRegister();

	AttachMinimapComponentsToOwner();
}

void UMetropiaWorldMinimapComponent::AttachMinimapComponentsToOwner()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetRootComponent())
	{
		return;
	}

	if (!RenderTarget2D)
	{
		// RenderTarget2D는 서브오브젝트가 아니라 런타임 렌더 리소스로 생성합니다.
		RenderTarget2D = UKismetRenderingLibrary::CreateRenderTarget2D(this);
	}

	// 생성자에서는 소유 액터의 RootComponent가 없을 수 있어 등록 시점에 붙입니다.
	if (CaptureSpringArm)
	{
		Owner->AddOwnedComponent(CaptureSpringArm);
		CaptureSpringArm->AttachToComponent(Owner->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		if (!CaptureSpringArm->IsRegistered())
		{
			CaptureSpringArm->RegisterComponent();
			CaptureSpringArm->bInheritPitch = false;
			CaptureSpringArm->bInheritYaw = false;
			CaptureSpringArm->bInheritRoll = false;
		}
	}

	if (SceneCaptureComponent)
	{
		Owner->AddOwnedComponent(SceneCaptureComponent);
		SceneCaptureComponent->AttachToComponent(CaptureSpringArm, FAttachmentTransformRules::KeepRelativeTransform, USpringArmComponent::SocketName);
		if (!SceneCaptureComponent->IsRegistered())
		{
			SceneCaptureComponent->RegisterComponent();
			
			// 캡처컴포넌트 설정
			SceneCaptureComponent->ProjectionType = ECameraProjectionMode::Orthographic;
			SetCaptureComponentFlags();
		}
		SceneCaptureComponent->TextureTarget = RenderTarget2D;
	}
}

void UMetropiaWorldMinimapComponent::SetCaptureComponentFlags()
{
	// -------------------------------------------------------------
	// 1. 미니맵에 절대 필요 없는 무거운 효과 끄기 (성능 확보)
	// -------------------------------------------------------------
	// 포스트 프로세싱 전체 끄기 (블룸, 렌즈 플레어, 모션 블러 등)
	SceneCaptureComponent->ShowFlags.SetPostProcessing(false);
	SceneCaptureComponent->ShowFlags.SetBloom(false);
	SceneCaptureComponent->ShowFlags.SetMotionBlur(false);
	SceneCaptureComponent->ShowFlags.SetDepthOfField(false);
	SceneCaptureComponent->ShowFlags.SetEyeAdaptation(false); // 미니맵 밝기가 맘대로 변하는 것 방지

	// 대기 및 볼류메트릭 효과 끄기 (미니맵을 뿌옇게 만드는 주범)
	SceneCaptureComponent->ShowFlags.SetAtmosphere(false);
	SceneCaptureComponent->ShowFlags.SetFog(false);
	SceneCaptureComponent->ShowFlags.SetVolumetricFog(false);
    
	// 그림자 및 빛 반사 효과 끄기 (기획에 따라 켤 수도 있지만, 보통 끕니다)
	SceneCaptureComponent->ShowFlags.SetDynamicShadows(false); 
	SceneCaptureComponent->ShowFlags.SetAmbientOcclusion(false);
	SceneCaptureComponent->ShowFlags.SetScreenSpaceReflections(false);

	// -------------------------------------------------------------
	// 2. 가시성 정리 (미니맵을 깔끔하게 만들기)
	// -------------------------------------------------------------
	// 이펙트나 데칼이 미니맵 시야를 가리는 것 방지
	SceneCaptureComponent->ShowFlags.SetParticles(false);
	SceneCaptureComponent->ShowFlags.SetDecals(false);
    
	// 미니맵에서 캐릭터나 특정 사물만 아이콘으로 띄울 거라면 SkeletalMesh도 끕니다.
	SceneCaptureComponent->ShowFlags.SetSkeletalMeshes(false);

	// -------------------------------------------------------------
	// 3. 미니맵 렌더 소스 설정
	// -------------------------------------------------------------
	// 조명 무시하고 텍스처 고유의 색상(Base Color)만 렌더링. 가장 가볍고 미니맵답게 나옴
	SceneCaptureComponent->CaptureSource = ESceneCaptureSource::SCS_BaseColor;
			
	// 필요없는 오브젝트 그리지않기
	SceneCaptureComponent->HiddenActors.Add(GetOwner());
}
