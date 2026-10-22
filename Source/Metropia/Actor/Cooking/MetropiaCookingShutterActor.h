/*
* [261021] 가게 셔터 액터 추가. 활성/비활성에 따라 메시 렌더링과 충돌을 함께 전환
* [261021] BeginPlay 초기화와 bInitiallyActive 제거. 시작 시 상태는 손님 스포너가 BeginPlay에서 정한다
* @date 2026-10-21
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaCookingShutterActor.generated.h"

class UStaticMeshComponent;

/**
 * @brief 요리 레벨의 가게 입구를 막는 셔터 액터
 * @details 활성화되면 셔터 메시가 보이고 충돌하며, 비활성화되면 메시가 숨겨지고 충돌이 꺼진다.
 *          손님 스포너가 영업 시작/종료에 맞춰 배열로 들고 있는 셔터를 일괄 전환한다.
 *          메시는 게임 중에만 숨기므로 에디터 뷰포트에서는 항상 보인다.
 *          이 액터는 스스로 초기 상태를 바꾸지 않는다(기본은 활성). 시작 시 상태는 스포너가 BeginPlay에서 정하므로
 *          액터들의 BeginPlay 순서와 상관없이 스포너의 결정이 유지된다.
 */
UCLASS()
class METROPIA_API AMetropiaCookingShutterActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaCookingShutterActor();

	// 셔터 메시의 렌더링과 충돌을 함께 켜고 끈다.
	UFUNCTION(BlueprintCallable, Category="Cooking|Shutter")
	void SetShutterActive(bool bActive);

	UFUNCTION(BlueprintPure, Category="Cooking|Shutter")
	bool IsShutterActive() const { return bShutterActive; }

	UStaticMeshComponent* GetShutterMesh() const { return ShutterMesh; }

protected:
	// 활성화되었을 때 셔터 메시에 적용할 충돌 활성 방식
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cooking|Shutter")
	TEnumAsByte<ECollisionEnabled::Type> ActiveCollisionEnabled = ECollisionEnabled::QueryAndPhysics;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cooking|Shutter", meta=(AllowPrivateAccess=true))
	TObjectPtr<UStaticMeshComponent> ShutterMesh;

	bool bShutterActive = true;
};
