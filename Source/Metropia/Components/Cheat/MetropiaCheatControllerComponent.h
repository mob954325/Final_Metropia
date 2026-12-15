/*
* [261112] bool 체크박스로 제어하는 플레이어 무적 치트 추가
* @date 2026-11-12
*/
/*
* [261106] 옵션 위젯 일반/고급 그래픽 탭 전환 활성화 체크박스 치트 추가 (기본 false)
*/
// @date 2026-11-06
/*
* [261006] 퀘스트 테스트 치트 추가 (발급 / 진행 +1 / 제거)
*/
// @date 2026-10-06

/**
 * @brief   PlayerController에 붙여 디버그 치트(Plastic Cheats)를 관리하는 컴포넌트.
 * @details 치트가 참조할 데이터는 EditDefaultsOnly 프로퍼티로 에디터에서 지정한다.
 *          치트 추가: dbg 멤버 + 등록 함수를 추가하고 RegisterCheats()에서 호출.
 *          치트 제거: 이 컴포넌트와 PlayerController의 CheatControllerComponent 멤버를 삭제.
 * @authors 강성근
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlasticCheats/Public/PlasticCheats.h"
#include "MetropiaCheatControllerComponent.generated.h"

class UDataTable;

UCLASS(ClassGroup=(Cheat), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaCheatControllerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaCheatControllerComponent();

	// 옵션 위젯의 일반/고급 그래픽 탭 버튼·Q/E 전환 사용 여부 (Alt+J 치트 체크박스 값)
	static bool IsOptionTabSwitchEnabled();

	// GAS IncomingDamage 처리 시 플레이어 무적 여부를 조회한다. 기본값은 false.
	static bool IsPlayerInvincibilityEnabled();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void RegisterCheats();
	void UnregisterCheats();

	// --- 치트: 아이템 지급 (ItemId로 1개) ---
	void GiveItemById(FName ItemId);

	// 치트가 ItemId를 조회할 카탈로그 데이터테이블 (DT_ItemCatalog). BP 컴포넌트 디테일에서 지정.
	UPROPERTY(EditDefaultsOnly, Category="Cheat")
	TObjectPtr<UDataTable> ItemCatalogDataTable;

	dbg::var<FString> GiveItemIdVar;
	// dbg::sig 는 이동 대입(operator=)이 private 라 지연 대입이 불가.
	// 이동 생성만 public 이므로 TOptional::Emplace 로 BeginPlay 때 지연 구성한다.
	TOptional<dbg::sig<void>> GiveItemSignal;
	dbg::connection           GiveItemConn;

	// --- 치트: 퀘스트 테스트 (대상 퀘스트 ID는 입력칸으로 지정, 기본값은 테스트 퀘스트) ---
	dbg::var<FString> QuestIdVar;
	TOptional<dbg::sig<void>> IssueQuestSignal;
	TOptional<dbg::sig<void>> AddQuestProgressSignal;
	TOptional<dbg::sig<void>> RemoveQuestSignal;
	dbg::connection           IssueQuestConn;
	dbg::connection           AddQuestProgressConn;
	dbg::connection           RemoveQuestConn;

	// --- 치트: 옵션 탭 전환 (타이틀처럼 이 컴포넌트가 없는 맵에서도 보이도록 모듈 로드 시 등록) ---
	static dbg::var<bool> OptionTabSwitchVar;
	static dbg::var<bool> PlayerInvincibilityVar;
};
