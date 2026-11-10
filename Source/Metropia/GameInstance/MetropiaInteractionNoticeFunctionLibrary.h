/*
* [261109] 호출 실패와 종료 시 독립 알림을 정리하는 API 추가
* @date 2026-11-09
*/
/*
* [261104] 효과 DT에 더할 호출기별 화면 오프셋 인자 추가
* @date 2026-11-04
*/
/*
* [261104] 알림 생성 시 화면 상단 중앙 고정 표시 옵션 전달
* @date 2026-11-04
*/
/*
* [261006] 액터, 문구, 효과 RowName으로 실행하는 공용 알림 API
* [261006] 문구 DT를 RowName으로 조회하는 정적 함수 추가
* @date 2026-10-06
*/
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MetropiaInteractionNoticeFunctionLibrary.generated.h"

UCLASS()
class METROPIA_API UMetropiaInteractionNoticeFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Metropia|Interaction|Notice")
	static void HideInteractionNotice(AActor* TargetActor);

	// 현재 월드의 로컬 플레이어 화면에 표시한다. 같은 액터의 이전 알림은 교체한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Interaction|Notice")
	static bool ShowInteractionNotice(AActor* TargetActor, const FText& Text, FName EffectRowName,
		bool bFixedToScreen = false, FVector2D AdditionalScreenOffset = FVector2D(0.0, 0.0));

	// 서브시스템이 로드한 문구 DT에서 RowName으로 문구를 가져온다. 없으면 빈 텍스트를 반환한다.
	UFUNCTION(BlueprintPure, Category="Metropia|Interaction|Notice", meta=(WorldContext="WorldContextObject"))
	static FText GetInteractionNoticeText(const UObject* WorldContextObject, FName TextRowName);
};
