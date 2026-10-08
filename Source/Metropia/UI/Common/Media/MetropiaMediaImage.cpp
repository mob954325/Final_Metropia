/*
* [261002] MediaPlayer/MediaTexture를 런타임에 만들어 소스를 한 번 재생하고 브러시에 연결
* @date 2026-10-02
*/

#include "MetropiaMediaImage.h"

#include "MediaPlayer.h"
#include "MediaSource.h"
#include "MediaTexture.h"

bool UMetropiaMediaImage::PlayOnce(UMediaSource* InMediaSource)
{
	if (!IsValid(InMediaSource))
	{
		return false;
	}

	if (!IsValid(MediaPlayer))
	{
		MediaPlayer = NewObject<UMediaPlayer>(this);
		MediaTexture = NewObject<UMediaTexture>(this);
		MediaTexture->SetMediaPlayer(MediaPlayer);
		// 런타임 생성 텍스처는 렌더 리소스를 직접 만들어야 한다.
		MediaTexture->UpdateResource();
		SetBrushResourceObject(MediaTexture);
	}

	// 반복 재생은 기본값(false)이고, PlayOnOpen 기본값(true)에 따라 열리는 즉시 재생된다.
	return MediaPlayer->OpenSource(InMediaSource);
}
