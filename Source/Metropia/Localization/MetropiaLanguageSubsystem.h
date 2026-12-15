/*
* [261120] 게임 언어(10개) 목록·현재 언어 조회·변경 저장을 담당하는 서브시스템 추가
* @date 2026-11-20
*/

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetropiaLanguageSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FMetropiaLanguageChangedEvent, const FString& /*Language*/);

/**
 * @brief 게임이 지원하는 언어 목록과 현재 언어를 관리한다
 * @details
 *		지원 언어: ko(원문), en, ja, zh-Hans, zh-Hant, es, fr, de, ru, pt-BR.
 *		패키지 게임: 언어와 로캘을 함께 바꾸고 GameUserSettings.ini [Internationalization]에 저장한다. 다음 실행 때 엔진이 그 값을 읽는다.
 *		에디터(PIE): 에디터 UI 언어는 건드리지 않고 게임 텍스트 미리보기 언어만 바꾼다. PIE가 끝나면 미리보기를 끈다.
 *		처음 실행에서 OS 언어가 지원 목록에 없으면 영어로 시작한다.
 */
UCLASS()
class METROPIA_API UMetropiaLanguageSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// 옵션 콤보 순서와 같은 지원 언어 목록(문화권 이름)
	static const TArray<FString>& GetSupportedLanguages();

	// 언어 이름을 그 언어로 표시한다(예: 日本語). 어떤 언어로 바꿔도 같은 글자로 보이게 번역하지 않는다.
	static FText GetLanguageDisplayName(const FString& Language);

	/* @Briefs 임의의 문화권 이름을 지원 언어 중 하나로 맞춘다
	 * @Details zh-CN → zh-Hans, zh-TW → zh-Hant, es-MX → es, pt-PT → pt-BR 처럼 상위 문화권과 언어 코드로 찾는다. 없으면 빈 문자열. */
	static FString FindSupportedLanguage(const FString& CultureName);

	// 지금 게임 텍스트에 쓰이는 지원 언어
	UFUNCTION(BlueprintPure, Category="Metropia|Language")
	FString GetCurrentLanguage() const { return CurrentLanguage; }

	// 게임 언어를 바꾸고 저장한다. 지원하지 않는 이름이면 무시한다.
	UFUNCTION(BlueprintCallable, Category="Metropia|Language")
	void SetLanguage(const FString& Language);

	// 언어가 바뀐 뒤 알린다. 텍스처 데칼처럼 FText가 아닌 리소스를 바꾸는 쪽이 구독한다.
	FMetropiaLanguageChangedEvent OnLanguageChanged;

	// 원문 언어. 이 언어로 되돌릴 때는 번역 대신 원문을 쓴다.
	static const TCHAR* NativeLanguage;
	// 지원하지 않는 OS 언어일 때와 번역 리소스가 없는 언어의 대체 언어
	static const TCHAR* DefaultLanguage;

private:
	FString CurrentLanguage;

	// 에디터에서 이 서브시스템이 게임 텍스트 미리보기를 켰는지. 켠 경우에만 끝날 때 끈다.
	bool bEnabledEditorPreview = false;
};
