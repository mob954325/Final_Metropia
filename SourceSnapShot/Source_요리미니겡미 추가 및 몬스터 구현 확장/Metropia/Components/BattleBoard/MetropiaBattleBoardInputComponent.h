#pragma once

#include "CoreMinimal.h"
#include "Metropia/Tags/FMetropiaGameplayTags.h"
#include "MetropiaBattleBoardInputComponent.generated.h"

class AMetropiaBattleBoardMapNodeActor;
/**
 * @class 보드에 사용할 플레이어 컨트롤러 
 * @authors 이성호
 * @brief 맵을 생성하고, 입력 이벤트 호출 시 Character클래스의 내용을 호출하는 내용이 있다. 
 * @details MetropiaPlayerController에서 AbilityInputTagPressed에 InputTag.M이나 LMB 누른걸 확인하고 맵 열기 및 이동 내용을 처리한다.
 */
UCLASS()
class METROPIA_API UMetropiaBattleBoardInputComponent : public UActorComponent
{
	GENERATED_BODY()
	
public:
	UMetropiaBattleBoardInputComponent();
	
	virtual void BeginPlay() override;
	
	void InputTagPressed(FGameplayTag InputTag);
	void InputTagReleased(FGameplayTag InputTag);
	void InputTagHeld(FGameplayTag InputTag);
	
	// 클릭 시 하는 행동
	void OnClickNode();
	
	// 지하철 맵 열기
	void OpenMap(ACharacter* character);
	
	// 지하철 맵 닫기
	void CloseMap(ACharacter* character);

	// 움직일 수 있는 위치인지 확인
	bool IsValidMove(const int targetIndex); // note 사용 안하고 있음, 기능 자체는 있어야할 거 같아서 남김, 해결되면 해당 주석 제거
	
	// 상태 변경이 반영된 맵 닫기 
	void CloseBattleBoard();
	
private:
	AMetropiaBattleBoardMapNodeActor* GetClickedNode(APlayerController* pc) const;
	
	UFUNCTION()
	void CreateCloseBattleBoardTimer(float time);
	
	void CloseBattleBoardEvent();
	
	FTimerHandle CloseBattleBoardTimerHandle;
};
