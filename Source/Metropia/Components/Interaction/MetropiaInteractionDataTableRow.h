/*
* [261006] BP 클래스별 상호작용 이름과 설명을 설정하는 DataTable 행 추가
* [261006] 아이콘 위젯의 로컬 오프셋 항목 추가
* [261006] 로컬 오프셋을 상호작용 기준점 오프셋(InteractionAnchorOffset)으로 변경
* @date 2026-10-06
*/

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MetropiaInteractionDataTableRow.generated.h"

class AActor;

USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaInteractionDataTableRow : public FTableRowBase
{
	GENERATED_BODY()

	// 선택한 BP 클래스와 정확히 일치하는 액터에 적용한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
	TSoftClassPtr<AActor> ActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
	FText TargetDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
	TArray<FText> InteractionActionTexts;

	// 상호작용 기준점의 오프셋. 아이콘 컴포넌트가 붙은 부모(캐릭터는 메시, 그 외는 루트) 기준 로컬 좌표이며 단위는 cm.
	// 아이콘 위젯의 위치와 호출 알림 위젯의 투영 원점에 적용된다. 표시 범위·행동 바·대상 선택 거리에는 영향이 없다.
	// 화면 공간 오프셋은 WBP_InteractionIcon의 Canvas 슬롯이 담당하므로 두지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
	FVector InteractionAnchorOffset = FVector::ZeroVector;
};
