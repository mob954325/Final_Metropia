/*
* [261120] 게임 언어에 맞춰 레벨의 글자 데칼 텍스처를 바꾸는 월드 서브시스템 추가
* @date 2026-11-20
*/

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MetropiaLocalizedDecalSubsystem.generated.h"

class UDecalComponent;
class ULevel;
class UMaterialInterface;
class UMetropiaLocalizedDecalSet;

/**
 * @brief 레벨에 놓인 튜토리얼·가게 안내 데칼을 현재 언어 텍스처로 바꾼다
 * @details
 *		게임 시작 시와 옵션에서 언어를 바꿀 때, 데칼 머티리얼의 텍스처 파라미터 값이 DecalSet 표에 있으면
 *		그 데칼에만 MID를 만들어 언어 텍스처를 넣는다. 원문 언어(한국어)로 돌아가면 원래 머티리얼로 되돌린다.
 *		레벨 에셋과 머티리얼 에셋은 바꾸지 않는다.
 *		표 경로는 DefaultGame.ini [/Script/Metropia.MetropiaLocalizedDecalSubsystem] DecalSet.
 */
UCLASS(Config=Game)
class METROPIA_API UMetropiaLocalizedDecalSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	// 지금 월드의 모든 데칼을 해당 언어 텍스처로 맞춘다.
	void ApplyLanguage(const FString& Language);

protected:
	UPROPERTY(Config)
	TSoftObjectPtr<UMetropiaLocalizedDecalSet> DecalSet;

private:
	void HandleLanguageChanged(const FString& Language);
	void HandleLevelAddedToWorld(ULevel* Level, UWorld* World);
	void ApplyToDecal(UDecalComponent* Decal, const UMetropiaLocalizedDecalSet& Set, const FString& Language);

	// 바꾼 데칼의 원래 머티리얼. 원문 언어로 돌아갈 때 되돌린다.
	TMap<TWeakObjectPtr<UDecalComponent>, TWeakObjectPtr<UMaterialInterface>> OriginalMaterials;

	FString AppliedLanguage;
	FDelegateHandle LanguageChangedHandle;
	FDelegateHandle LevelAddedHandle;
};
