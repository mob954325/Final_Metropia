/**
 * @class : 캐릭터가 화면에 보이는 방식을 관리하는 컴포넌트입니다
 * @details : 내 캐릭터와 다른 플레이어의 머티리얼 구분, 네임태그, 머리 위 체력바 연결을 담당합니다
 * @authors : 이창진
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaCharacterPresentationComponent.generated.h"

class UMaterialInterface;
class UMetropiaCharacterHealthBar;
class UWidgetComponent;

UCLASS(ClassGroup=(Metropia), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaCharacterPresentationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaCharacterPresentationComponent();

	// 캐릭터 표시 관련 초기 세팅을 실행합니다
	void InitializePresentation();

	// 다음 틱에 외형 머티리얼을 다시 적용하도록 요청합니다
	void RequestAppearanceRefresh();

	// 다음 틱에 머리 위 네임태그를 다시 갱신하도록 요청합니다
	void RequestNameTagRefresh();

protected:
	 // 내 캐릭터 / 다른 플레이어 구분 머티리얼을 적용할 슬롯 수입니다
	 // 보통 몸통 머티리얼 슬롯 몇 개만 바꾸기 위해 사용합니다
	UPROPERTY(EditDefaultsOnly, Category="Appearance", meta=(ClampMin="0"))
	int32 ViewerDependentMaterialSlotCount = 2;

	 // 다른 플레이어에게 보일 때 사용할 머티리얼 목록입니다
	 // 로컬 플레이어가 아닌 캐릭터를 색으로 구분할 때 사용합니다
	UPROPERTY(EditDefaultsOnly, Category="Appearance")
	TArray<TSoftObjectPtr<UMaterialInterface>> OtherPlayerMaterials;

private:
	//현재 화면 기준으로 캐릭터 머티리얼을 적용합니다
	void RefreshAppearance();

	// 캐릭터의 원래 머티리얼을 저장해둡니다
	void CacheSelfMaterials();

	// 이 화면에서 다른 플레이어용 머티리얼을 써야 하는지 판단합니다
	bool ShouldUseOtherPlayerMaterials() const;

	// 네임태그용 WidgetComponent를 찾습니다
	UWidgetComponent* FindNameTagWidgetComponent();

	// 머리 위 네임태그 텍스트를 현재 PlayerState 값으로 갱신합니다
	void RefreshNameTag();

	// 머리 위 체력바 위젯을 찾습니다
	UMetropiaCharacterHealthBar* FindCharacterHealthBarWidget();

	// 머리 위 체력바가 이 캐릭터의 ASC를 보도록 연결합니다
	void InitializeCharacterHealthBar();

	// 현재 전용 서버에서 실행 중인지 확인합니다
	bool IsDedicatedServer() const;

	// 원래 캐릭터 머티리얼 캐시입니다
	// 로컬 캐릭터 표시로 돌아갈 때 다시 적용할 재료를 보관합니다
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> CachedSelfMaterials;

	// 한 번 찾은 네임태그 WidgetComponent 캐시입니다
	// 매번 컴포넌트 목록을 뒤지지 않도록 저장합니다
	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> CachedNameTagWidgetComponent;

	// 한 번 찾은 체력바 위젯 캐시입니다
	// 체력바 초기화나 갱신 때 다시 찾는 비용을 줄입니다
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaCharacterHealthBar> CachedCharacterHealthBar;
};
