/*
* [261030] 손님 리타게팅 비교용 테스트 액터: 원본(Manny)과 타깃(손님) 메시를 나란히 놓고 같은 애님을 재생한다
* @date 2026-10-30
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaRetargetTestActor.generated.h"

class UAnimSequenceBase;
class UIKRetargeter;
class USceneComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class UMetropiaRetargetTestAnimInstance;

/**
 * @brief 리타게터 에셋(RTG_Crowd_S2 등)의 결과를 PIE에서 눈으로 확인하는 개발용 테스트 액터
 * @details 개발자 폴더의 L_CustomerRetargetTest 레벨에 놓아 쓴다. 게임 로직에는 쓰지 않는다.
 *			SourceMesh가 원본 애님을 그대로 재생하고, TargetMesh는 같은 포즈를 Retargeter로 변환해 보여 준다.
 *			애님 BP도, 리타게팅된 애님 에셋 복사본도 필요 없다. 리타게터를 고친 뒤 ReinitializeRetargeter(키 I)로 바로 다시 본다.
 *
 *			PIE 키: N 다음 애님 / B 이전 애님 / ] [ 10개씩 / P 일시정지 / L 루프 토글 / I 리타게터 다시 초기화
 */
UCLASS()
class METROPIA_API AMetropiaRetargetTestActor : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaRetargetTestActor();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, CallInEditor, Category="RetargetTest")
	void NextAnimation();

	UFUNCTION(BlueprintCallable, CallInEditor, Category="RetargetTest")
	void PreviousAnimation();

	// 10개씩 건너뛴다(애님이 수백 개라서).
	UFUNCTION(BlueprintCallable, CallInEditor, Category="RetargetTest")
	void NextAnimationBig();

	UFUNCTION(BlueprintCallable, CallInEditor, Category="RetargetTest")
	void PreviousAnimationBig();

	UFUNCTION(BlueprintCallable, CallInEditor, Category="RetargetTest")
	void TogglePause();

	UFUNCTION(BlueprintCallable, CallInEditor, Category="RetargetTest")
	void ToggleLoop();

	// 리타게터 에셋을 수정한 뒤 PIE를 끄지 않고 다시 적용한다.
	UFUNCTION(BlueprintCallable, CallInEditor, Category="RetargetTest")
	void ReinitializeRetargeter();

	UFUNCTION(BlueprintCallable, Category="RetargetTest")
	void PlayAnimationAt(int32 Index);

	UFUNCTION(BlueprintPure, Category="RetargetTest")
	int32 GetCurrentIndex() const { return CurrentIndex; }

	// 메시가 지정된 모든 타깃의 리타게터 프로세서가 초기화됐는지(소스/타깃 IK Rig와 메시가 맞는지).
	UFUNCTION(BlueprintPure, Category="RetargetTest")
	bool IsRetargeterReady() const;

	// 개별 타깃의 초기화 여부. 메시가 지정되지 않은 타깃은 false.
	UFUNCTION(BlueprintPure, Category="RetargetTest")
	bool IsTargetReady(const USkeletalMeshComponent* Target) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="RetargetTest")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="RetargetTest")
	TObjectPtr<USkeletalMeshComponent> SourceMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="RetargetTest")
	TObjectPtr<USkeletalMeshComponent> TargetMesh;

	// 두 번째 타깃(같은 스켈레톤을 쓰는 다른 체형, 예: Crowd_L). TargetSkeletalMeshL이 비어 있으면 쓰지 않는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="RetargetTest")
	TObjectPtr<USkeletalMeshComponent> TargetMeshL;

	// 원본 -> 타깃 리타게터 에셋. 원본/타깃 메시는 이 에셋의 소스/타깃 IK Rig와 호환되는 메시여야 한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RetargetTest")
	TObjectPtr<UIKRetargeter> Retargeter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RetargetTest")
	TObjectPtr<USkeletalMesh> SourceSkeletalMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RetargetTest")
	TObjectPtr<USkeletalMesh> TargetSkeletalMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RetargetTest")
	TObjectPtr<USkeletalMesh> TargetSkeletalMeshL;

	// 재생할 원본 애님 목록(원본 메시의 스켈레톤용 애님).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RetargetTest")
	TArray<TObjectPtr<UAnimSequenceBase>> Animations;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RetargetTest")
	int32 StartIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RetargetTest", meta=(ClampMin="0.05"))
	float PlayRate = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RetargetTest")
	bool bLoop = true;

	// 루프가 꺼져 있을 때 끝나면 다음 애님으로 넘어간다(마지막이면 처음으로).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RetargetTest")
	bool bAutoAdvance = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RetargetTest")
	bool bShowScreenInfo = true;

private:
	void ApplyMeshes();
	void BindKeys();
	void StepAnimation(int32 Delta);
	// 메시가 지정된 타깃 컴포넌트만 모은다.
	TArray<USkeletalMeshComponent*> GetActiveTargets() const;
	UMetropiaRetargetTestAnimInstance* GetTargetAnimInstance(const USkeletalMeshComponent* Target) const;
	void ShowScreenInfo() const;

	int32 CurrentIndex = INDEX_NONE;
	bool bPaused = false;
};
