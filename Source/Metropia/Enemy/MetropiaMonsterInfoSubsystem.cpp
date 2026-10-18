/*
* [261015] 시작 시 몬스터 정보 DT를 읽어 BP CDO의 MonsterTag를 덮어쓰는 서브시스템 추가
*/
// @date 2026-10-15
#include "MetropiaMonsterInfoSubsystem.h"

#include "Engine/DataTable.h"
#include "MetropiaEnemyCharacterBase.h"
#include "MetropiaMonsterInfoSettings.h"
#include "MetropiaMonsterInfoTypes.h"

void UMetropiaMonsterInfoSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UDataTable* MonsterInfoTable = GetDefault<UMetropiaMonsterInfoSettings>()->MonsterInfoTable.LoadSynchronous();
	if (!IsValid(MonsterInfoTable))
	{
		UE_LOG(LogTemp, Warning, TEXT("Monster Info: MonsterInfoTable is not set in Project Settings. BP default MonsterTag is used."));
		return;
	}

	TSet<const UClass*> AppliedClasses;
	MonsterInfoTable->ForeachRow<FMetropiaMonsterInfoTableRow>(TEXT("UMetropiaMonsterInfoSubsystem::Initialize"),
		[&AppliedClasses](const FName& RowName, const FMetropiaMonsterInfoTableRow& Row)
		{
			UClass* MonsterClass = Row.MonsterClass.LoadSynchronous();
			if (MonsterClass == nullptr || !Row.MonsterTag.IsValid())
			{
				UE_LOG(LogTemp, Error, TEXT("Monster Info: row '%s' has no MonsterClass or MonsterTag."), *RowName.ToString());
				return;
			}
			if (AppliedClasses.Contains(MonsterClass))
			{
				UE_LOG(LogTemp, Error, TEXT("Monster Info: row '%s' duplicates class '%s'. Ignored."), *RowName.ToString(), *MonsterClass->GetName());
				return;
			}
			AppliedClasses.Add(MonsterClass);
			MonsterClass->GetDefaultObject<AMetropiaEnemyCharacterBase>()->MonsterTag = Row.MonsterTag;
		});
}
