/*
* [261109] 완료 퀘스트 UI 유지 시간(CompletedEntryHoldTime) 추가, FadeOutTimeout은 UI 연출 대기용으로 의미 변경
* @date 2026-11-09
* [261105] 영업·탈출 완료 대상 목록을 QuestFlowDataAsset으로 이전
* @date 2026-11-05
* [261023] 영업 종료·탈출 결과 알림의 완료 대상 타입을 MANUAL로 안내
* [261001] 퀘스트 DataTable과 진행 DataAsset을 지정하는 프로젝트 세팅 추가
* [261015] 카테고리별 순서·금액 분기 FlowDataAsset 설정 추가
* [261015] 영업 종료 버튼에서 완료할 상호작용 퀘스트 ID 목록 설정 추가
* [261015] 던전 결과창(탈출 성공·실패) 표시 시 완료할 상호작용 퀘스트 ID 목록 설정 추가
* [261016] 제거 전 FadeOut 연출 대기 제한 시간 설정 추가
*/
// @date 2026-10-01
// @date 2026-10-15
// @date 2026-10-23
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetropiaQuestSettings.generated.h"

class UDataTable;
class UMetropiaQuestProgressDataAsset;
class UMetropiaQuestFlowDataAsset;

/**
 * @brief 퀘스트 세팅 클래스
 * @details 프로젝트 세팅에서 퀘스트 정의 DataTable과 진행 상태 DataAsset을 지정한다.
 */
UCLASS(Config=Game, DefaultConfig)
class METROPIA_API UMetropiaQuestSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// 퀘스트 정의 테이블. 행 구조체는 FMetropiaQuestTableRow, 행 이름이 퀘스트 ID다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Quest")
	TSoftObjectPtr<UDataTable> QuestTable;

	// 현재 진행 중인 퀘스트와 달성 카운트를 기록할 DataAsset
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Quest")
	TSoftObjectPtr<UMetropiaQuestProgressDataAsset> ProgressDataAsset;

	// 카테고리별 진행 순서와 금액 반복 분기. 미지정이면 자동 플로우를 시작하지 않는다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Quest")
	TSoftObjectPtr<UMetropiaQuestFlowDataAsset> FlowDataAsset;

	// 퀘스트는 완료 즉시 제거되고 다음 퀘스트가 발급된다. UI는 완료된 퀘스트를 이 시간(초) 동안 완료 상태로 보여준 뒤 FadeOut한다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Quest", meta=(ClampMin="0.0"))
	float CompletedEntryHoldTime = 3.0f;

	// UI의 FadeOut 연출이 끝나기를 기다리는 최대 시간(초). 이 시간이 지나면 연출이 끝나지 않아도 다음 퀘스트 표시로 넘어간다.
	// 0 이하이면 FadeOut 없이 바로 넘어간다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Quest", meta=(ClampMin="0.0"))
	float FadeOutTimeout = 2.0f;

};
