#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaBattleBoardMapNodeActor.generated.h"

class UWidgetComponent;
class UBattleBoardActorWidget;
class UTextRenderComponent;
class AMetropiaBattleBoardPlatformActor;

/**
 * @class 미니맵에서 사용하는 노드 엑터 클래스
 * @authors 이성호
 * @brief 해당 클래스와 직접적으로 연관된 맵 엑터가 저장되어있음.
 */
UCLASS()
class METROPIA_API AMetropiaBattleBoardMapNodeActor : public AActor
{
	GENERATED_BODY()
	
public:	
	AMetropiaBattleBoardMapNodeActor();

protected:
	virtual void BeginPlay() override;

public:	
	void SetPlatformActor(AMetropiaBattleBoardPlatformActor* actor);
	AMetropiaBattleBoardPlatformActor* GetPlatformActor();
	
	virtual void OnClick();
	virtual void OnHover();
	void OnActiveEscape();
	void OnActiveLock();
	void OnActiveHunting();
	void OnActiveMedical();
	void ResetMaterial();
	
	UFUNCTION(blueprintCallable)
	void SetMapNameText(FText text);
	
private:
	void SetNodeMaterial(UMaterialInterface* materialPtr) const;
	void ClickEvent();
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MiniMapNode",  meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> rootScene;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MiniMapNode",  meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> mesh;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MiniMapNode",  meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> highlightMesh;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MiniMapNode", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> BattleBoardActorWidget;
	
	// 해당 노드와 관련된 맵 엑터
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MiniMapNode", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AMetropiaBattleBoardPlatformActor> platformActor;

	// 기본으로 사용할 머터리얼 ( 되돌리기 용 )
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMapNode", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> defaultMaterial;
	
	// 클릭 시 잠깐 교체할 머터리얼
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMapNode", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> clickedMaterial;
	
	// 마우스 올려둘 때 표시할 머터리얼
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMapNode", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> hoverMaterial;
	
	// 탈출가능 노드 일 때 사용할 머터리얼
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMapNode", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> escapeMaterial;
	
	// 노드 잠길 때 사용하는 머터리얼
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMapNode", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> lockMaterial;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMapNode", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> huntingMaterial;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMapNode", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> medicalMaterial;
	
	
	// 클릭 머터리얼 유지 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MiniMapNode", meta = (AllowPrivateAccess = "true"))
	float clickedMaterialDuration = 0.2f;

	// 클릭시 생성되는 타이머 핸들
	FTimerHandle OnClickTimerHandle;
	
	// 타이머 이벤트 실행중인지 확인하는 변수
	bool IsExecuting = false;
	
	UBattleBoardActorWidget* GetBattleBoardActorWidget();
	void SetText_BattleBoardActorWidget(const FText& Text);
};
