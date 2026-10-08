#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "MetropiaSoundTypes.h"

/**
 * @brief 사운드 매니페스트(CSV/JSON) 형식
 */
enum class EMetropiaSoundManifestFormat : uint8
{
	CSV,
	JSON
};

/**
 * @brief 매니페스트 파싱 결과. 유효한 엔트리와 행별 오류를 함께 담는다.
 */
struct FMetropiaSoundManifestParseResult
{
	TArray<FMetropiaSoundEntry> Entries;
	TArray<FString> Errors;
};

/**
 * @brief 사운드 매니페스트를 FMetropiaSoundEntry 배열로 바꾸는 순수 파서.
 * @details Slate와 파일 I/O를 모른다 — 문자열만 받아 결과만 돌려준다.
 *          Sound 필드는 채우지 않는다(사람이 듣고 지정하거나, 위젯이 자동 연결 옵션으로 채운다).
 */
class FMetropiaSoundManifestImporter
{
public:
	static FMetropiaSoundManifestParseResult ParseManifest(const FString& Text, EMetropiaSoundManifestFormat Format);

	// 네이밍 삼위일체: SoundId와 같은 이름의 사운드 에셋을 기대한다.
	// 규칙이 바뀌면 이 함수만 고치면 된다.
	static FString ResolveExpectedAssetName(FName SoundId);

	static bool TryParseCategory(const FString& Text, EMetropiaSoundCategory& OutCategory);
};

#endif
