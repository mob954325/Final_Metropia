/*
* [261120] 원문(한국어) 데칼 텍스처를 언어별 텍스처로 잇는 데이터 에셋 추가
* @date 2026-11-20
*/

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MetropiaLocalizedDecalSet.generated.h"

class UTexture;

// 원문 텍스처 하나와 언어별 대체 텍스처
USTRUCT(BlueprintType)
struct FMetropiaLocalizedDecalEntry
{
	GENERATED_BODY()

	// 레벨 데칼 머티리얼에 들어 있는 원문(한국어) 텍스처
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	TSoftObjectPtr<UTexture> SourceTexture;

	// 언어(문화권 이름) → 그 언어 텍스처. 없는 언어는 FallbackLanguage 텍스처를 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	TMap<FString, TSoftObjectPtr<UTexture>> LanguageTextures;
};

/**
 * @brief 글자가 들어간 데칼 텍스처를 언어에 맞게 고르는 표
 * @details UMetropiaLocalizedDecalSubsystem이 레벨의 데칼 머티리얼 텍스처 파라미터 값을 SourceTexture와 비교해 바꾼다.
 */
UCLASS(BlueprintType)
class METROPIA_API UMetropiaLocalizedDecalSet : public UDataAsset
{
	GENERATED_BODY()

public:
	// 데칼 머티리얼(M_DECAL_CHALK, M_DECAL_DARK)의 텍스처 파라미터 이름
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	FName TextureParameterName = TEXT("DecalTextrue");

	// 해당 언어 텍스처가 없을 때 쓸 언어
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	FString FallbackLanguage = TEXT("en");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Decal")
	TArray<FMetropiaLocalizedDecalEntry> Entries;

	/* @Briefs 원문 텍스처와 언어로 바꿔 쓸 텍스처를 찾는다
	 * @Details 원문 언어거나 표에 없는 텍스처면 nullptr(원래 머티리얼 유지). 언어 텍스처가 없으면 대체 언어 텍스처. */
	UTexture* ResolveTexture(const UTexture* Source, const FString& Language, const FString& NativeLanguage) const;
};
