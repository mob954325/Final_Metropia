/*
* [261105] 장사 레벨 후처리 외곽선 머티리얼을 레벨 시작 때 카메라에 미리 붙이는 함수 추가(KAN-1131)
* @date 2026-11-05
*/

#include "MetropiaCookingCameraPostProcess.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

namespace MetropiaCookingCameraPostProcess
{
	namespace
	{
		// 0.1초 간격으로 최대 5초까지 카메라를 기다린다.
		constexpr float RetryInterval = 0.1f;
		constexpr int32 MaxAttempts = 50;

		bool TryAddToPlayerCamera(const AActor* Owner, UMaterialInterface* Material)
		{
			const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(Owner, 0);
			const AActor* ViewTarget = IsValid(PlayerController) ? PlayerController->GetViewTarget() : nullptr;
			UCameraComponent* Camera = IsValid(ViewTarget) ? ViewTarget->FindComponentByClass<UCameraComponent>() : nullptr;
			if (!IsValid(Camera))
			{
				return false;
			}
			// 같은 재질은 중복 등록되지 않는다. 포커스 때 다시 불려도 가중치만 갱신된다.
			Camera->AddOrUpdateBlendable(Material, 1.f);
			return true;
		}

		void ScheduleRetry(TWeakObjectPtr<AActor> WeakOwner, TWeakObjectPtr<UMaterialInterface> WeakMaterial, int32 AttemptsLeft)
		{
			AActor* Owner = WeakOwner.Get();
			UWorld* World = IsValid(Owner) ? Owner->GetWorld() : nullptr;
			if (!World || AttemptsLeft <= 0)
			{
				return;
			}

			FTimerHandle Handle;
			World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([WeakOwner, WeakMaterial, AttemptsLeft]()
			{
				AActor* RetryOwner = WeakOwner.Get();
				UMaterialInterface* RetryMaterial = WeakMaterial.Get();
				if (!IsValid(RetryOwner) || !IsValid(RetryMaterial) || TryAddToPlayerCamera(RetryOwner, RetryMaterial))
				{
					return;
				}
				ScheduleRetry(WeakOwner, WeakMaterial, AttemptsLeft - 1);
			}), RetryInterval, false);
		}
	}

	void WarmUp(AActor* Owner, UMaterialInterface* Material)
	{
		if (!IsValid(Owner) || !IsValid(Material))
		{
			return;
		}

		const UMaterial* BaseMaterial = Material->GetMaterial();
		if (!BaseMaterial || BaseMaterial->MaterialDomain != MD_PostProcess)
		{
			return;
		}

		if (!TryAddToPlayerCamera(Owner, Material))
		{
			ScheduleRetry(Owner, Material, MaxAttempts);
		}
	}
}
