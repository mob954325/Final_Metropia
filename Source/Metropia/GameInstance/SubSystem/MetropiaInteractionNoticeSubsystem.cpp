/*
* [261006] 상호작용 알림 문구 DT를 로드해 보관하는 서브시스템 추가
* @date 2026-10-06
*/
#include "MetropiaInteractionNoticeSubsystem.h"

#include "Engine/DataTable.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionNoticeSettings.h"
#include "Metropia/UI/Common/Interaction/MetropiaInteractionNoticeTypes.h"

void UMetropiaInteractionNoticeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UMetropiaInteractionNoticeSettings* Settings = GetDefault<UMetropiaInteractionNoticeSettings>();
	if (IsValid(Settings))
	{
		TextTable = Settings->TextTable.LoadSynchronous();
	}

	if (!IsValid(TextTable) || TextTable->GetRowStruct() != FMetropiaInteractionNoticeTextRow::StaticStruct())
	{
		UE_LOG(LogTemp, Warning, TEXT("InteractionNotice: TextTable이 없거나 행 구조체가 다릅니다."));
		TextTable = nullptr;
	}
}

bool UMetropiaInteractionNoticeSubsystem::FindNoticeText(FName TextRowName, FText& OutText) const
{
	if (!IsValid(TextTable) || TextRowName.IsNone())
	{
		return false;
	}

	const FMetropiaInteractionNoticeTextRow* Row = TextTable->FindRow<FMetropiaInteractionNoticeTextRow>(
		TextRowName, TEXT("FindNoticeText"));
	if (!Row)
	{
		UE_LOG(LogTemp, Warning, TEXT("InteractionNotice: 문구 행을 찾을 수 없습니다: %s"), *TextRowName.ToString());
		return false;
	}

	OutText = Row->Text;
	return true;
}
