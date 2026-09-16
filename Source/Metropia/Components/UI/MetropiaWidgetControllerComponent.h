#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "MetropiaWidgetControllerComponent.generated.h"

class APlayerController;
class UBaseWidget;

/**
 * @class : 위젯 입력을 처리하는 액터 컴포넌트
 * @detail : 입력 태그를 받아 시스템 메뉴 표시 태그와 일치하면 소유 컨트롤러의 BaseWidget에 메뉴 생성을 요청한다.
 * @author : 강성근
 */
UCLASS(ClassGroup=(UI), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaWidgetControllerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaWidgetControllerComponent();

	bool InputTagPressed(FGameplayTag InputTag);

protected:
	UPROPERTY(EditDefaultsOnly, Category="SystemMenu|Input", meta=(Categories="InputTag"))
	FGameplayTag ShowSystemMenuInputTag;

private:
	bool IsShowSystemMenuInput(FGameplayTag InputTag) const;
	APlayerController* GetOwningPlayerController() const;
	UBaseWidget* GetBaseWidget() const;
};
