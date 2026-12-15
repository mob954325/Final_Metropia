/*
* [261120] 게임 언어(10개) 목록·현재 언어 조회·변경 저장을 담당하는 서브시스템 추가
* [261120] 게임 로컬라이제이션 미리보기 호출을 WITH_EDITOR로 감싸 Shipping 빌드 오류 수정
* @date 2026-11-20
*/

#include "MetropiaLanguageSubsystem.h"

#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Misc/ConfigCacheIni.h"

const TCHAR* UMetropiaLanguageSubsystem::NativeLanguage = TEXT("ko");
const TCHAR* UMetropiaLanguageSubsystem::DefaultLanguage = TEXT("en");

void UMetropiaLanguageSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

#if WITH_EDITOR
	if (GIsEditor)
	{
		// 에디터에서는 미리보기가 켜져 있으면 그 언어, 아니면 원문 언어로 시작한다.
		FTextLocalizationManager& LocManager = FTextLocalizationManager::Get();
		const FString PreviewLanguage = LocManager.IsGameLocalizationPreviewEnabled()
			? FindSupportedLanguage(LocManager.GetConfiguredGameLocalizationPreviewLanguage()) : FString();
		CurrentLanguage = PreviewLanguage.IsEmpty() ? FString(NativeLanguage) : PreviewLanguage;
		return;
	}
#endif

	CurrentLanguage = FindSupportedLanguage(FInternationalization::Get().GetCurrentLanguage()->GetName());
	if (CurrentLanguage.IsEmpty())
	{
		// 지원하지 않는 OS 언어면 영어로 시작한다. 사용자가 고른 값이 아니므로 저장하지 않는다.
		CurrentLanguage = DefaultLanguage;
		FInternationalization::Get().SetCurrentLanguage(CurrentLanguage);
	}
}

void UMetropiaLanguageSubsystem::Deinitialize()
{
#if WITH_EDITOR
	if (bEnabledEditorPreview)
	{
		// PIE에서 바꾼 언어가 에디터 화면에 남지 않게 한다.
		FTextLocalizationManager::Get().DisableGameLocalizationPreview();
		bEnabledEditorPreview = false;
	}
#endif
	OnLanguageChanged.Clear();
	Super::Deinitialize();
}

const TArray<FString>& UMetropiaLanguageSubsystem::GetSupportedLanguages()
{
	static const TArray<FString> Languages = {
		TEXT("ko"), TEXT("en"), TEXT("ja"), TEXT("zh-Hans"), TEXT("zh-Hant"),
		TEXT("es"), TEXT("fr"), TEXT("de"), TEXT("ru"), TEXT("pt-BR")
	};
	return Languages;
}

FText UMetropiaLanguageSubsystem::GetLanguageDisplayName(const FString& Language)
{
	const TCHAR* Name = Language == TEXT("ko") ? TEXT("한국어")
		: Language == TEXT("en") ? TEXT("English")
		: Language == TEXT("ja") ? TEXT("日本語")
		: Language == TEXT("zh-Hans") ? TEXT("简体中文")
		: Language == TEXT("zh-Hant") ? TEXT("繁體中文")
		: Language == TEXT("es") ? TEXT("Español")
		: Language == TEXT("fr") ? TEXT("Français")
		: Language == TEXT("de") ? TEXT("Deutsch")
		: Language == TEXT("ru") ? TEXT("Русский")
		: Language == TEXT("pt-BR") ? TEXT("Português (Brasil)")
		: *Language;
	return FText::AsCultureInvariant(Name);
}

FString UMetropiaLanguageSubsystem::FindSupportedLanguage(const FString& CultureName)
{
	if (CultureName.IsEmpty())
	{
		return FString();
	}

	const TArray<FString>& Languages = GetSupportedLanguages();
	// zh-CN → zh-Hans-CN, zh-CN, zh-Hans, zh 순서로 상위 문화권을 본다.
	for (const FString& Candidate : FInternationalization::Get().GetPrioritizedCultureNames(CultureName))
	{
		if (const FString* Found = Languages.FindByPredicate([&Candidate](const FString& L) { return L.Equals(Candidate, ESearchCase::IgnoreCase); }))
		{
			return *Found;
		}
	}

	// 지역만 다른 경우(pt-PT, es-MX 등)는 언어 코드가 같은 지원 언어로 맞춘다.
	FString LanguageCode = CultureName;
	LanguageCode.Split(TEXT("-"), &LanguageCode, nullptr);
	if (const FString* Found = Languages.FindByPredicate([&LanguageCode](const FString& L) { return L.StartsWith(LanguageCode + TEXT("-"), ESearchCase::IgnoreCase) || L.Equals(LanguageCode, ESearchCase::IgnoreCase); }))
	{
		return *Found;
	}
	return FString();
}

void UMetropiaLanguageSubsystem::SetLanguage(const FString& Language)
{
	const FString Supported = FindSupportedLanguage(Language);
	if (Supported.IsEmpty() || Supported == CurrentLanguage)
	{
		return;
	}

#if WITH_EDITOR
	if (GIsEditor)
	{
		FTextLocalizationManager& LocManager = FTextLocalizationManager::Get();
		if (Supported == NativeLanguage)
		{
			LocManager.DisableGameLocalizationPreview();
			bEnabledEditorPreview = false;
		}
		else
		{
			LocManager.EnableGameLocalizationPreview(Supported);
			bEnabledEditorPreview = true;
		}
	}
	else
#endif
	if (FInternationalization::Get().SetCurrentLanguageAndLocale(Supported))
	{
		GConfig->SetString(TEXT("Internationalization"), TEXT("Language"), *Supported, GGameUserSettingsIni);
		GConfig->SetString(TEXT("Internationalization"), TEXT("Locale"), *Supported, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	else
	{
		return;
	}

	CurrentLanguage = Supported;
	OnLanguageChanged.Broadcast(CurrentLanguage);
}
