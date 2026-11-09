/*
* [261104] ScreenOffset은 화면 고정 안내의 WBP 배치 기준 이동에도 적용
* @date 2026-11-04
*/
/*
* [261006] 상호작용 알림의 문구를 제외한 DT 효과 프리셋 정의
* [261006] 알림 문구 DT 행 구조체 추가
* [261006] LocalWorldOffset 원점에 아이콘 컴포넌트 기준점이 적용됨을 주석에 추가
* @date 2026-10-06
*/
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Fonts/SlateFontInfo.h"
#include "MetropiaInteractionNoticeTypes.generated.h"

// 알림 문구 DT의 행. RowName으로 조회하며 효과는 EffectRow가 따로 담당한다.
USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaInteractionNoticeTextRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice", meta=(MultiLine="true"))
	FText Text;
};

USTRUCT(BlueprintType)
struct METROPIA_API FMetropiaInteractionNoticeEffectRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice")
	FLinearColor TextColor = FLinearColor(1.f, 0.05f, 0.05f, 1.f);

	// FontObject가 비어 있으면 엔진 기본 복합 폰트를 사용한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice")
	FSlateFontInfo Font;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice", meta=(ClampMin="1"))
	int32 FontSize = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice", meta=(ClampMin="0.01", Units="s"))
	float Duration = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice", meta=(ClampMin="0.0", Units="s"))
	float FadeInTime = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice", meta=(ClampMin="0.0", Units="s"))
	float FadeOutTime = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice")
	bool bBlink = true;

	// 한 번의 Fade In/Out이 끝난 뒤 다음 Fade In까지 투명하게 대기하는 시간.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice", meta=(ClampMin="0.0", Units="s", EditCondition="bBlink"))
	float BlinkInterval = 0.3f;

	// 기존 상호작용 UI의 액터 로컬 위치에 추가한다. 단위는 cm.
	// [261006 변경] InteractionBar 기준은 제거됨. 부모 액터 위치를 원점으로 한 액터 로컬 오프셋이다.
	// [261006 추가] 아이콘 컴포넌트가 있으면 DT_InteractionData의 기준점 오프셋이 적용된 위치가 원점이고, 방향·스케일은 액터 기준이다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice")
	FVector LocalWorldOffset = FVector::ZeroVector;

	// 기존 상호작용 UI의 화면 오프셋에 추가한다. Y 음수는 위쪽. UMG DPI 좌표.
	// [261006 변경] InteractionBar 기준은 제거됨. 부모 액터의 화면 투영 위치에 더해지는 오프셋이다.
	// [261104] 화면 고정 안내는 WBP의 상단 중앙 배치를 기준으로 배경과 글자를 함께 이동한다. X 양수는 오른쪽, Y 양수는 아래쪽이다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Notice")
	FVector2D ScreenOffset = FVector2D(0.f, -100.f);
};
