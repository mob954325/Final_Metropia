/*
* [260729] 데이터테이블 기반 대화 재생 추가: FConversationTableRow, PlayScene/Next, 글자 단위 타이핑 연출
* [260729] 부모 클래스를 UCommonActivatableWidget으로 변경. 비활성화 시 타이핑 타이머를 정리한다
* [260729] SceneNum 제거. 데이터테이블 첫 열은 RowName으로 소비되므로 재생 순서를 RowName으로 판단한다
* @date 2026-07-29
*/

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Engine/DataTable.h"
#include "MetropiaConversationWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;

/**
 * @class : 대화 스크립트 한 줄의 데이터입니다.
 * @authors : 강성근
*/
USTRUCT(BlueprintType)
struct METROPIA_API FConversationTableRow : public FTableRowBase
{
	GENERATED_BODY()

	// 재생 단위 식별자. PlayScene에 넘긴 값과 일치하는 행들만 모아서 재생한다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FName SceneId;

	// 말하는 캐릭터 이름. TextBlock_Name에 들어간다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Character;

	// 대화 내용. TextBlock_Description에 한 글자씩 채워진다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Script;
	
	// 2026-07-30 이창진
	// 현재 대사에서 표시할 캐릭터 표정 식별자
	// 예: Img_Byori_Default, Img_Byori_Serious, Img_Byori_Angry
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FName CharacterFace;
};
	
// 마지막 대사에서 Next()를 호출했을 때 브로드캐스트된다
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMetropiaConversationFinished);

/**
 * @class : 대화 위젯입니다. 대화주자의 이름, 내용을 설정할수 있습니다.
 * @authors : 강성근
*/
UCLASS()
class METROPIA_API UMetropiaConversationWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
public:
	/*
	 * @Briefs : SceneId에 해당하는 대사들을 RowName 순서대로 찾아 첫 줄부터 재생한다
	 * @Details : 일치하는 행이 없으면 경고 로그를 남기고 곧바로 OnConversationFinished를 브로드캐스트한다
	 */
	UFUNCTION(BlueprintCallable, Category="Metropia|Conversation")
	void PlayScene(FName SceneId);

	/*
	 * @Briefs : 타이핑 중이면 현재 대사를 즉시 전부 표시하고, 이미 다 표시됐으면 다음 대사로 넘긴다
	 * @Details : 입력 바인딩은 이 위젯이 하지 않는다. 블루프린트나 호출하는 액터가 원하는 입력에 연결한다
	 */
	UFUNCTION(BlueprintCallable, Category="Metropia|Conversation")
	void Next();

	// 현재 대화의 남은 대사를 모두 건너뛰고 즉시 종료한다
	UFUNCTION(BlueprintCallable, Category="Metropia|Conversation")
	void SkipToEnd();
	
	// 현재 대사가 아직 다 표시되지 않았는지. 입력 안내 아이콘 표시 등에 쓴다
	UFUNCTION(BlueprintPure, Category="Metropia|Conversation")
	bool IsTyping() const;

	UPROPERTY(BlueprintAssignable, Category="Metropia|Conversation")
	FMetropiaConversationFinished OnConversationFinished;

	// 재생할 대사가 담긴 데이터테이블. 행 구조는 FConversationTableRow
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Conversation")
	TObjectPtr<UDataTable> ConversationTable;

	// 초당 표시할 글자 수. 0이면 타이핑 없이 즉시 전문을 표시한다
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Conversation", meta=(ClampMin="0.0"))
	float TypingSpeed = 30.0f;

	// 데이터테이블의 CharacterFace 이름과 실제 표정 텍스처를 연결한다.
	// Key 예: Img_Byori_Default / Value: 해당 Texture2D
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Conversation|Character Face")
	TMap<FName, TObjectPtr<UTexture2D>> CharacterFaceTextures;

protected:
	virtual void NativeDestruct() override;

	// 비활성화는 파괴와 달라 타이머가 그대로 살아있다. 숨겨진 위젯에 타이핑이 계속되지 않게 여기서도 정리한다
	virtual void NativeOnDeactivated() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Name;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Description;

	// 위젯 블루프린트의 캐릭터 썸네일 이미지. 이름이 정확히 Img_ChaThumbnail이어야 한다.
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> Img_ChaThumbnail;

private:
	void ShowCurrentLine();
	void StartTypingTimer();
	void StopTypingTimer();
	void UpdateTyping();
	// 타이핑을 끝내고 현재 대사 전문을 표시한다
	void CompleteTyping();
	// VisibleCharCount만큼 잘라낸 문자열을 TextBlock_Description에 넣는다
	void ApplyVisibleText();
	// 현재 데이터테이블 행의 CharacterFace 키에 맞는 텍스처를 적용한다
	void ApplyCharacterFace(FName CharacterFace);
	// 재생 상태를 비우고 OnConversationFinished를 브로드캐스트한다
	void FinishConversation();

	// 재생 중인 대사들. RowName 오름차순. 데이터테이블 리로드로 행 포인터가 무효해지는 걸 피해 값으로 복사한다
	TArray<FConversationTableRow> ActiveLines;

	// 재생 중이 아니면 INDEX_NONE
	int32 CurrentLineIndex = INDEX_NONE;

	// 현재 대사 원문. 매 갱신마다 FText 변환을 반복하지 않도록 캐시한다
	FString CurrentScript;

	// 표시된 글자 수. 실수로 누적해서 TypingSpeed가 프레임레이트보다 높아도 속도가 맞는다
	float VisibleCharCount = 0.0f;

	FTimerHandle TypingTimerHandle;

	// 타이핑 갱신 주기. 표시 글자 수는 델타 타임으로 계산하므로 이 값이 타이핑 속도를 좌우하지는 않는다
	static constexpr float TypingTimerInterval = 1.0f / 60.0f;
};
