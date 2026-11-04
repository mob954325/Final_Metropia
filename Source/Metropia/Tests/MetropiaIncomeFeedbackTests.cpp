#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Metropia/UI/Cooking/InCome/IncomeWidget.h"

// UIncomeWidget이 friend로 선언한 클래스 이름이다. 비공개 상태와 BindWidget 멤버에 접근한다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIncomeFeedbackTest,
	"Metropia.Cooking.IncomeFeedback.GainAndDeductionColors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FIncomeFeedbackTest::RunTest(const FString& Parameters)
{
	FEditorScriptExecutionGuard ScriptExecutionGuard;
	UGameInstance* Instance = NewObject<UGameInstance>(GEngine);
	Instance->InitializeStandalone();
	UWorld* World = Instance->GetWorld();

	UIncomeWidget* Widget = NewObject<UIncomeWidget>(World);
	Widget->WidgetTree = NewObject<UWidgetTree>(Widget);
	UCanvasPanel* Root = Widget->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CanvasPanel_Root"));
	Widget->WidgetTree->RootWidget = Root;
	Widget->Text_Label = Widget->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Text_Label"));
	Widget->Text_Value = Widget->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Text_Value"));
	Root->AddChildToCanvas(Widget->Text_Label);
	Root->AddChildToCanvas(Widget->Text_Value);
	// 완료 효과음은 이 테스트의 대상이 아니므로 사운드 서브시스템을 건드리지 않게 끈다.
	Widget->CompletionSoundId = NAME_None;
	Widget->LossSoundId = NAME_None;

	const auto Number = [](int64 Value) { return FText::AsNumber(Value).ToString(); };
	const auto SameColor = [](const FSlateColor& Actual, const FLinearColor& Expected)
	{
		return Actual.GetSpecifiedColor().Equals(Expected);
	};
	TestTrue(TEXT("Loss color is red"), Widget->LossColor.R > Widget->LossColor.G && Widget->LossColor.R > Widget->LossColor.B);

	// 첫 값 표시는 연출 없이 값만 맞춘다.
	Widget->SetMoneyAmount(100000, false, 0);
	TestFalse(TEXT("First amount has no feedback"), Widget->bFeedbackPlaying);

	// 영업 밖의 감소는 빨강 연출로 재생된다.
	Widget->SetMoneyAmount(20000, false, -80000);
	TestTrue(TEXT("Deduction outside a round plays feedback"), Widget->bFeedbackPlaying);
	TestTrue(TEXT("Feedback is marked as deduction"), Widget->bDeductionFeedback);
	TestEqual(TEXT("Popup shows the deducted amount"), Widget->Text_Gain->GetText().ToString(), FString(TEXT("-")) + Number(80000));
	TestTrue(TEXT("Popup is red"), SameColor(Widget->Text_Gain->GetColorAndOpacity(), Widget->LossColor));
	TestTrue(TEXT("Sparkle is red"), SameColor(Widget->Text_Sparkle->GetColorAndOpacity(), Widget->LossColor));
	TestTrue(TEXT("Value starts red"), SameColor(Widget->Text_Value->GetColorAndOpacity(), Widget->LossColor));

	// 숫자는 이전 값에서 새 값으로 내려가며, 도중에는 두 값 사이에 있다.
	Widget->NativeTick(FGeometry(), 0.3f);
	TestTrue(TEXT("Counting down stays above the new amount"), Widget->DisplayedMoney > 20000.0);
	TestTrue(TEXT("Counting down starts below the old amount"), Widget->DisplayedMoney < 100000.0);
	TestTrue(TEXT("Value stays red while counting"), SameColor(Widget->Text_Value->GetColorAndOpacity(), Widget->LossColor));
	Widget->NativeTick(FGeometry(), 1.0f);
	TestFalse(TEXT("Deduction feedback ends"), Widget->bFeedbackPlaying);
	TestEqual(TEXT("Final value is the new amount"), Widget->Text_Value->GetText().ToString(), Number(20000));

	// 영업 중 증가는 기존처럼 노랑 연출이다.
	Widget->SetMoneyAmount(0, true, 0);
	Widget->SetMoneyAmount(500, true, 500);
	TestTrue(TEXT("Gain in a round plays feedback"), Widget->bFeedbackPlaying);
	TestFalse(TEXT("Gain is not a deduction"), Widget->bDeductionFeedback);
	TestEqual(TEXT("Popup shows the gained amount"), Widget->Text_Gain->GetText().ToString(), FString(TEXT("+")) + Number(500));
	TestTrue(TEXT("Gain popup keeps the gain color"), SameColor(Widget->Text_Gain->GetColorAndOpacity(), Widget->GainColor));
	TestTrue(TEXT("Gain value keeps the gain color"), SameColor(Widget->Text_Value->GetColorAndOpacity(), Widget->GainColor));
	Widget->FinishFeedback();

	// 영업 밖의 증가는 연출하지 않는다.
	Widget->SetMoneyAmount(2000, false, 1500);
	TestFalse(TEXT("Gain outside a round has no feedback"), Widget->bFeedbackPlaying);

	// 같은 값이 다시 들어와도 진행 중인 감소 연출을 끊지 않는다.
	Widget->SetMoneyAmount(1000, false, -1000);
	TestTrue(TEXT("Second deduction plays feedback"), Widget->bFeedbackPlaying);
	Widget->SetMoneyAmount(1000, false, -1000);
	TestTrue(TEXT("Repeated refresh keeps the deduction playing"), Widget->bFeedbackPlaying);
	Widget->FinishFeedback();

	Instance->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
