#include "MetropiaCameraShake.h"

UMetropiaCameraShake::UMetropiaCameraShake(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 루트 패턴은 만들지 않는다. 부모를 이것으로 바꾼 BP(도마 쉐이크 등)는 자기 루트를 그대로 쓴다.
}

float UMetropiaCameraShake::GetReturnTimeOf(const UCameraShakeBase* Shake)
{
	const UMetropiaCameraShake* MetropiaShake = Cast<UMetropiaCameraShake>(Shake);
	return MetropiaShake ? FMath::Max(0.f, MetropiaShake->ReturnTime) : 0.f;
}
