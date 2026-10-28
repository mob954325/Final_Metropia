#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaEnemyWidgetComponent.generated.h"

class UMetropiaCharacterHealthBar;
/**
 * @brief 적 체력등 정보 보여주는 컴포넌트
 * @authors 이성호
 * @details MetropiaCharacterPresentationComponent랑 비슷하게 동작하는 컴포넌트로
 *			주로 적에게 사용할 엑터 컴포넌트다.
 *			이름을 길어서 Presentation대신 View라는 단어를 사용했고,
 *			최초 생성 목적은 체력 위젯 생성이다.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class METROPIA_API UMetropiaEnemyWidgetComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UMetropiaEnemyWidgetComponent();

	// 표시 관련 초기 세팅
	void InitializeView();
	
	void HiddenWidget();

	void ShowWidget();

	// 풀에서 되살아날 때 체력바를 숨긴 채로 연출을 멈추고 체력을 보간 없이 맞춘다. 보이는 것은 시야 게이팅이 맡는다. ( 261022 )
	void ResetForReuse();

private:
	// 머리 위 체력바 위젯을 찾습니다
	UMetropiaCharacterHealthBar* FindCharacterHealthBarWidget();

	// 머리 위 체력바가 이 캐릭터의 ASC를 보도록 연결합니다
	void InitializeCharacterHealthBar();
	
	// 한 번 찾은 체력바 위젯 캐시입니다
	UPROPERTY(Transient)
	TObjectPtr<UMetropiaCharacterHealthBar> CachedCharacterHealthBar;
};
