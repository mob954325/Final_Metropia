/*
* [261120] 원문(한국어) 데칼 텍스처를 언어별 텍스처로 잇는 데이터 에셋 추가
* @date 2026-11-20
*/

#include "MetropiaLocalizedDecalSet.h"

#include "Engine/Texture.h"

UTexture* UMetropiaLocalizedDecalSet::ResolveTexture(const UTexture* Source, const FString& Language, const FString& NativeLanguage) const
{
	if (!Source || Language == NativeLanguage)
	{
		return nullptr;
	}

	const FSoftObjectPath SourcePath(Source);
	for (const FMetropiaLocalizedDecalEntry& Entry : Entries)
	{
		if (Entry.SourceTexture.ToSoftObjectPath() != SourcePath)
		{
			continue;
		}
		const TSoftObjectPtr<UTexture>* Found = Entry.LanguageTextures.Find(Language);
		if (!Found || Found->IsNull())
		{
			Found = Entry.LanguageTextures.Find(FallbackLanguage);
		}
		return Found ? Found->LoadSynchronous() : nullptr;
	}
	return nullptr;
}
