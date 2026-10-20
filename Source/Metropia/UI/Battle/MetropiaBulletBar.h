// [260914] KAN-667 남은 탄약수 표시 제거

/**
 * @class : HUD에 있는 남은 탄환 바입니다.
 * @authors : 이창진
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "GameplayTagContainer.h"
#include "Types/Inv_GridTypes.h"
#include "MetropiaBulletBar.generated.h"

class UTextBlock;
class AMetropiaPlayerController;
class UInv_InventoryComponent;
class UInv_InventoryItem;

UCLASS()
class METROPIA_API UMetropiaBulletBar : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar_Bullet;
	
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TextBlock_Bullet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Bullet", meta=(ClampMin="1"))
	int32 MaxDisplayedBulletCount = 100;

	UFUNCTION(BlueprintCallable, Category="Metropia|Bullet")
	void SetOwnerPlayerController(AMetropiaPlayerController* InPlayerController);

	UFUNCTION(BlueprintCallable, Category="Metropia|Bullet")
	void SetInventoryComponent(UInv_InventoryComponent* InInventoryComponent);

	UFUNCTION(BlueprintPure, Category="Metropia|Bullet")
	int32 GetBulletCount() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Bullet")
	FGameplayTag GetCurrentAmmoItemType() const;

	UFUNCTION(BlueprintPure, Category="Metropia|Bullet")
	float GetBulletPercent() const;

	UFUNCTION(BlueprintCallable, Category="Metropia|Bullet")
	void RefreshBulletBar();
	
	UFUNCTION(BlueprintCallable, Category="Metropia|Font")
	void SetFontSize(float FontSize);
	
	UFUNCTION(BlueprintCallable, Category="Metropia|Font")
	void SetFontTextContent(FText TextContent);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Font")
	float TextFontSize = 20.0f;

	// 탄창 뒤에 무기가 들고 있는 예비 탄약을 함께 표시할지. ( 260910 : KAN-611 )
	// 끄면 "장탄 / 탄창크기"만 남는다. 그러면 총 32발을 든 무기가 8발짜리로 보이고,
	// 기본 권총의 무한 탄약도 화면에 드러나지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Bullet")
	bool bShowReserveAmmo = true;
	
	// 탄창과 예비 탄약 사이에 넣을 구분자.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Bullet", meta=(EditCondition="bShowReserveAmmo"))
	FString ReserveSeparator = TEXT(" | ");

	// 예비가 무한인 무기(기본 권총)에 숫자 대신 표시할 문자.
	// 폰트에 무한 기호 글리프가 없어 두부가 보이면 여기서 "무한" 같은 글자로 바꾼다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metropia|Bullet", meta=(EditCondition="bShowReserveAmmo"))
	FString InfiniteReserveLabel = TEXT("∞");

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UPROPERTY()
	TObjectPtr<AMetropiaPlayerController> OwnerPlayerController;

	UPROPERTY()
	TObjectPtr<UInv_InventoryComponent> InventoryComponent;

	int32 LastDisplayedBulletCount = INDEX_NONE;
	int32 LastDisplayedMagazineSize = INDEX_NONE;
	int32 LastDisplayedReserveAmmo = INDEX_NONE;

	// 탄창 표기 뒤에 예비 탄약을 덧붙인 문자열을 만든다. ( 260910 : KAN-611 )
	FString BuildAmmoText(int32 BulletCount, int32 DisplayMax) const;

	// 장착한 원거리 무기를 한 번만 찾아 장탄/탄창/예비를 같이 읽는다. 무기가 없으면 모두 0.
	void ReadEquippedAmmo(int32& OutLoadedAmmo, int32& OutMagazineSize, int32& OutReserveAmmo) const;

	void BindInventoryDelegates();
	void UnbindInventoryDelegates();
	void BindItemStackDelegates();
	void UnbindItemStackDelegates();

	UFUNCTION()
	void HandleInventoryItemAdded(UInv_InventoryItem* Item);

	UFUNCTION()
	void HandleInventoryItemRemoved(UInv_InventoryItem* Item);

	UFUNCTION()
	void HandleInventoryItemChanged(UInv_InventoryItem* Item);

	UFUNCTION()
	void HandleInventoryItemStackCountChanged(UInv_InventoryItem* Item, int32 NewStackCount);

	UFUNCTION()
	void HandleInventoryStackChanged(const FInv_SlotAvailabilityResult& Result);
};
