#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaActorBattlTutorialActor.generated.h"

class AMetropiaEnemyCharacterBase;
class UMetropiaTutorialImagePopupWidget;
class UMetropiaTutorialImageDataAsset;
// 전투 레벨 튜토리얼 위젯 관리 함수
UCLASS()
class METROPIA_API AMetropiaActorBattlTutorialActor : public AActor
{
	GENERATED_BODY()
	
public:
	AMetropiaActorBattlTutorialActor();

protected:
	virtual void BeginPlay() override;
	virtual void Tick( float DeltaTime ) override;

public:
	// DA_Tutorial_Battle 할당
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TObjectPtr<UMetropiaTutorialImageDataAsset> TutorialDataAsset;

	// WBP_Tutorial_Battle 할당
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tutorial")
	TSubclassOf<UMetropiaTutorialImagePopupWidget> TutorialWidgetClass;

	// true면 위젯 클릭 시 제거 대신 다음 튜토리얼 이미지로 진행
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	bool bAdvanceOnClick = false;

	// bAdvanceOnClick 사용 시 이 인덱스까지 표시한 뒤 다음 클릭에서 제거. INDEX_NONE이면 배열 끝까지 진행
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	int32 ClickAdvanceLastIndex = INDEX_NONE;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Tutorial")
	int CurrentTutorialIndex = INDEX_NONE;
	
	UPROPERTY(editAnywhere, BlueprintReadWrite, Category = "Tutorial")
	TArray<TObjectPtr<AMetropiaEnemyCharacterBase>> targets; 
	
private:
	UPROPERTY()
	TObjectPtr<UMetropiaTutorialImagePopupWidget> CurrentTutorialWidget;

public:
	// Index에 해당하는 튜토리얼 이미지 생성 및 표시
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void CreateTutorialTextureByIndex(int32 Index);

	// Index에 해당하는 튜토리얼 이미지 제거
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void RemoveTutorialTextureByIndex(int32 Index);

	// 현재 표시 중인 튜토리얼 제거
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void RemoveCurrentTutorialTexture();
	
	// 현재 텍스처에서 다음 텍스처로 교체
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void ShowNextTutorialTexture();

private:
	void CheckEnemyArray();
	
	bool IsValidTutorialIndex(int32 Index) const;

	// 위젯 클릭 시 호출
	UFUNCTION()
	void HandleTutorialWidgetClicked();
	
	FTimerHandle TimerHandle;	
	
	bool bIsPlayCombatParmingTutorial = false;
};
