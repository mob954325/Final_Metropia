/*
* [260805] DT2Fragment 툴 탭 등록 클래스 신규 작성
*/

/**
 * @brief	DT2Fragment 툴 창을 Tools 메뉴와 탭 매니저에 등록한다.
 * @date	2026-08-05
 * @note	FMetropiaSoundManagerEditor 와 동일한 구조를 따른다.
 */

#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"

class FSpawnTabArgs;
class SDockTab;

class FDT2FragToolTab
{
public:
	void Register();
	void Unregister();

private:
	TSharedRef<SDockTab> SpawnToolTab(const FSpawnTabArgs& SpawnTabArgs);
	void RegisterMenus();
	void OpenTool();
};

#endif
