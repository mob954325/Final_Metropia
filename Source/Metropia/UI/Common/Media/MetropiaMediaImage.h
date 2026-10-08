/*
* [261002] 미디어 소스를 한 번만 재생하는 이미지 위젯 추가
* @date 2026-10-02
*/

#pragma once

#include "CoreMinimal.h"
#include "Components/Image.h"
#include "MetropiaMediaImage.generated.h"

class UMediaPlayer;
class UMediaSource;
class UMediaTexture;

/**
 * @details
 * @details [261002] 영상(UMediaSource)을 이미지 브러시로 보여주는 위젯. PlayOnce로 소스를 넘기면 별도 재생 호출 없이
 *			처음부터 한 번만 재생하고, 끝나면 마지막 프레임을 유지한다. 오디오는 출력하지 않는다.
 *			MediaPlayer와 MediaTexture는 PlayOnce에서 런타임에 만들기 때문에 머티리얼 에셋이 필요 없다.
 * @authors 강성근
 */
UCLASS()
class METROPIA_API UMetropiaMediaImage : public UImage
{
	GENERATED_BODY()

public:
	/**
	 * @brief 미디어 소스를 열어 처음부터 한 번 재생한다.
	 * @details 위젯 생성 직후(NativeOnInitialized)에 호출해도 된다. Slate가 만들어지기 전에 브러시만 지정해 두면
	 *			이후 RebuildWidget에서 반영된다. 재생 중에 다시 호출하면 새 소스로 교체한다.
	 * @return 소스가 비어 있거나 열기 요청이 즉시 실패하면 false
	 */
	UFUNCTION(BlueprintCallable, Category="Media")
	bool PlayOnce(UMediaSource* InMediaSource);

private:
	UPROPERTY(Transient)
	TObjectPtr<UMediaPlayer> MediaPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UMediaTexture> MediaTexture;
};
