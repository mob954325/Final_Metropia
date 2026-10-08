/*
* [260729] BP(SCS)에서 만든 위젯 컴포넌트를 네이티브 포인터에 이름으로 연결하는 처리 추가
* [260729] 에디터 뷰포트에도 반영되도록 BeginPlay 대신 OnConstruction에서 처리
* [260729] 위젯 컴포넌트 3개를 UMetropiaStationName 1개로 대체. LineColor 주입과
*          RenderTarget 렌더링(StationRT 주입)을 OnConstruction에서 처리
* [260730] 패키징 빌드의 레벨 배치 액터에는 OnConstruction이 호출되지 않아
*          BeginPlay에서 머티리얼 수집·색 주입·RT 렌더를 다시 수행
* @date 2026-07-30
*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetropiaStationSign.generated.h"

class FWidgetRenderer;
class UMaterialInstanceDynamic;
class UMetropiaStationName;
class UTextureRenderTarget2D;

UCLASS()
class METROPIA_API AMetropiaStationSign : public AActor
{
	GENERATED_BODY()

public:
	AMetropiaStationSign();

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText PrevName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText NextName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText CurrName;

	// @Briefs 표지판 머티리얼의 LineColor 파라미터로 주입되는 노선 색.
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FColor LineColor = FColor::White;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void BeginDestroy() override;

	// @Briefs RenderTarget에 그려낼 역명 위젯 클래스.
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UMetropiaStationName> StationNameWidgetClass;

	// @Briefs 역명 위젯을 그려낼 RenderTarget 해상도.
	UPROPERTY(EditDefaultsOnly)
	FIntPoint StationRenderTargetSize = FIntPoint(1024, 256);

private:
	/*
	 * @Briefs staSign 접두사를 가진 StaticMesh 컴포넌트의 머티리얼을 MID로 교체해 모은다.
	 * @Details CreateDynamicMaterialInstance는 이미 MID면 그것을 반환하므로 반복 호출해도
	 *          앞서 주입한 파라미터가 날아가지 않는다.
	 */
	void CollectSignMaterials();

	// @Briefs 모아둔 머티리얼에 LineColor를 주입한다.
	void ApplyLineColor();

	// @Briefs 역명 위젯을 RenderTarget에 그려 StationRT 파라미터로 주입한다.
	// @Details OnConstruction 시점엔 Slate/RHI가 아직 준비되지 않아 조용히 실패할 수 있어
	//          BeginPlay에서 재시도한다(StationRT가 텅 빈 채로 남는 버그 대응).
	void DrawStationNameToRenderTarget();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> SignMaterials;

	UPROPERTY(Transient)
	TObjectPtr<UMetropiaStationName> StationNameWidget;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> StationRenderTarget;

	// UObject가 아니라 UPROPERTY로 잡을 수 없다. BeginDestroy에서 BeginCleanup으로 넘긴다.
	FWidgetRenderer* WidgetRenderer = nullptr;
};
