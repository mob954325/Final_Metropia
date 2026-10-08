
#include "BusinessCookWidget.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Input/CommonBoundActionButton.h"
#include "Kismet/KismetSystemLibrary.h"

void UBusinessCookWidget::OnGameStarted_Implementation()
{
}

void UBusinessCookWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (ConfirmBoundActionButton)
	{
		ConfirmHandle = ConfirmBoundActionButton->OnPressed().AddUObject(this, &UBusinessCookWidget::StartGame);
	}
	
	if (EscapeBoundActionButton)
	{
		EscapeHandle = EscapeBoundActionButton->OnPressed().AddUObject(this, &UBusinessCookWidget::OnPressedCancel);
	}
}

void UBusinessCookWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	
	if (bIsStarted)
	{
		UpdateConfirmLine(InDeltaTime);
	}
}

void UBusinessCookWidget::StartGame()
{
	// 게임시작
	CacheSuccessPointRange();
	if (!bHasSuccessPointRange)
	{
		UKismetSystemLibrary::PrintString(GetWorld(), TEXT("성공 범위를 찾아낼수 없음!!"));
	}
	
	bIsStarted = bHasSuccessPointRange;
	OnGameStarted();
	
	// 바인딩 갈아치우기
	ConfirmBoundActionButton->OnPressed().Remove(ConfirmHandle);
	ConfirmHandle = ConfirmBoundActionButton->OnPressed().AddUObject(this, &UBusinessCookWidget::OnPressedConfirm);
}

void UBusinessCookWidget::SetFoodName(const FName FoodRowName)
{
	if (FoodRowName != NAME_None)
	{
		FoodNameText->SetText(FText::FromName(FoodRowName));
	}
}

void UBusinessCookWidget::OnPressedConfirm()
{
	if (!bIsStarted)
	{
		return;
	}
	
	bIsStarted = false;
	
	if (IsConfirmLineInSuccessPoint())
	{
		OnSuccess();
		return;
	}
	
	OnFail();
}

void UBusinessCookWidget::OnPressedCancel()
{
	if (ConfirmBoundActionButton)
	{
		ConfirmBoundActionButton->OnPressed().RemoveAll(this);
	}
	
	if (EscapeBoundActionButton)
	{
		EscapeBoundActionButton->OnPressed().RemoveAll(this);
	}
	
	// 체킹 바 초기화시키기
	InitConfirmBar();
	
	DeactivateWidget();
}

void UBusinessCookWidget::UpdateConfirmLine(float InDeltaTime)
{
	if (!bHasSuccessPointRange)
	{
		StopWithFail();
		return;
	}
	
	UCanvasPanelSlot* ConfirmLineSlot = GetCanvasPanelSlot(ConfirmLine.Get());
	if (!ConfirmLineSlot)
	{
		StopWithFail();
		return;
	}
	
	const FVector2D CurrentPosition = ConfirmLineSlot->GetPosition();
	const float NextX = CurrentPosition.X + LineSpeed * InDeltaTime;
	
	if (NextX > ProgressImageRightX)
	{
		ConfirmLineSlot->SetPosition(FVector2D(ProgressImageRightX, CurrentPosition.Y));
		StopWithFail();
		return;
	}
	
	ConfirmLineSlot->SetPosition(FVector2D(NextX, CurrentPosition.Y));
}

// 요리게임 성공시
void UBusinessCookWidget::OnSuccess()
{
	UKismetSystemLibrary::PrintString(GetWorld(), TEXT("요리 성공"));
	OnCookCompletedSignature.Broadcast(true);
	OnCookCompletedSignature.Clear();
	
	OnPressedCancel();
}

// 요리게임 실패시
void UBusinessCookWidget::OnFail()
{
	UKismetSystemLibrary::PrintString(GetWorld(), TEXT("요리 실패"));
	OnCookCompletedSignature.Broadcast(false);
	OnCookCompletedSignature.Clear();
	
	OnPressedCancel();
}

// 이미지의 캔버스패널 가져오기
UCanvasPanelSlot* UBusinessCookWidget::GetCanvasPanelSlot(UImage* Image) const
{
	if (!Image)
	{
		return nullptr;
	}
	
	return Cast<UCanvasPanelSlot>(Image->Slot);
}

float UBusinessCookWidget::GetCanvasSlotLeftX(const UCanvasPanelSlot* CanvasSlot) const
{
	if (!CanvasSlot)
	{
		return 0.0f;
	}
	
	return CanvasSlot->GetPosition().X - CanvasSlot->GetSize().X * CanvasSlot->GetAlignment().X;
}

float UBusinessCookWidget::GetCanvasSlotRightX(const UCanvasPanelSlot* CanvasSlot) const
{
	if (!CanvasSlot)
	{
		return 0.0f;
	}
	
	return GetCanvasSlotLeftX(CanvasSlot) + CanvasSlot->GetSize().X;
}

float UBusinessCookWidget::GetNormalizedProgressX(float CanvasX) const
{
	const float ProgressWidth = ProgressImageRightX - ProgressImageLeftX;
	if (FMath::IsNearlyZero(ProgressWidth))
	{
		return 0.0f;
	}
	
	return (CanvasX - ProgressImageLeftX) / ProgressWidth;
}

void UBusinessCookWidget::CacheSuccessPointRange()
{
	bHasSuccessPointRange = false;
	
	UCanvasPanelSlot* ProgressImageSlot = GetCanvasPanelSlot(ProgressImage.Get());
	UCanvasPanelSlot* SuccessPointImageSlot = GetCanvasPanelSlot(SuccessPointImage.Get());
	if (!ProgressImageSlot || !SuccessPointImageSlot)
	{
		return;
	}
	
	const float ProgressWidth = ProgressImageSlot->GetSize().X;
	if (FMath::IsNearlyZero(ProgressWidth))
	{
		return;
	}
	
	ProgressImageLeftX = GetCanvasSlotLeftX(ProgressImageSlot);
	ProgressImageRightX = ProgressImageLeftX + ProgressWidth;
	
	const float SuccessPointLeftX = GetCanvasSlotLeftX(SuccessPointImageSlot);
	const float SuccessPointRightX = GetCanvasSlotRightX(SuccessPointImageSlot);
	
	SuccessPointStartRate = FMath::Clamp(GetNormalizedProgressX(SuccessPointLeftX), 0.0f, 1.0f);
	SuccessPointEndRate = FMath::Clamp(GetNormalizedProgressX(SuccessPointRightX), 0.0f, 1.0f);
	
	if (SuccessPointStartRate > SuccessPointEndRate)
	{
		Swap(SuccessPointStartRate, SuccessPointEndRate);
	}
	
	bHasSuccessPointRange = true;
}

bool UBusinessCookWidget::IsConfirmLineInSuccessPoint() const
{
	if (!bHasSuccessPointRange)
	{
		return false;
	}
	
	const UCanvasPanelSlot* ConfirmLineSlot = GetCanvasPanelSlot(ConfirmLine.Get());
	if (!ConfirmLineSlot)
	{
		return false;
	}
	
	const float ConfirmLineRate = GetNormalizedProgressX(ConfirmLineSlot->GetPosition().X);
	return ConfirmLineRate >= SuccessPointStartRate && ConfirmLineRate <= SuccessPointEndRate;
}

void UBusinessCookWidget::StopWithFail()
{
	if (!bIsStarted)
	{
		return;
	}
	
	bIsStarted = false;
	OnFail();
}

void UBusinessCookWidget::InitConfirmBar() const
{
	if (UCanvasPanelSlot* ConfirmLineSlot = GetCanvasPanelSlot(ConfirmLine.Get()))
		ConfirmLineSlot->SetPosition(FVector2D(0.0f, 0.0f));
}