#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MetropiaLootNotificationListWidget.generated.h"

class UMetropiaLootNotificationEntryWidget;
class UTexture2D;
class UVerticalBox;

/**
* @b아rief 아이템 획득 내용을 리스트로 보여주는 위젯
* @author 이성호
* @details UMetropiaLootNotificationEntryWidget를 나열해서 보여준다.
*		   이벤트 연결은 MetropiaLootableActor의 BeginPlay에서 연결한다.
* */
UCLASS(Blueprintable)
class METROPIA_API UMetropiaLootNotificationListWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void AddAcquiredItem(FText Name, int32 Count, UTexture2D* Icon);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UVerticalBox> ItemList;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Loot")
	TSubclassOf<UMetropiaLootNotificationEntryWidget> EntryWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Loot|Layout", meta=(ClampMin="0.0"))
	float EntrySpacing = 6.f;

private:
	UFUNCTION()
	void HandleEntryExpired(UMetropiaLootNotificationEntryWidget* Entry);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMetropiaLootNotificationEntryWidget>> Entries;

	static constexpr int32 MaxEntries = 5;
};
