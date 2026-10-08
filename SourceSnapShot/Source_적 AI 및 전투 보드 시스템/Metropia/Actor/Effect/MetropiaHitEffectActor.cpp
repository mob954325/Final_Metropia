/*
* [260714] 탄착 지점 피격 이펙트 위젯을 표시하는 월드 액터 신규 작성
* @date 2026-07-14
*/

#include "MetropiaHitEffectActor.h"

#include "Blueprint/UserWidget.h"
#include "Components/WidgetComponent.h"

AMetropiaHitEffectActor::AMetropiaHitEffectActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// 스크린 스페이스 위젯컴포넌트 설정 (BattleDamageWidget의 컴포넌트 설정 선례를 따른다)
	HitEffectWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("HitEffectWidgetComponent"));
	HitEffectWidgetComponent->SetupAttachment(GetRootComponent());
	HitEffectWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	HitEffectWidgetComponent->SetDrawAtDesiredSize(true);
	HitEffectWidgetComponent->SetPivot(FVector2D(0.5f, 0.5f));
	HitEffectWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMetropiaHitEffectActor::InitHitEffect(TSubclassOf<UUserWidget> InWidgetClass)
{
	if (!InWidgetClass || !IsValid(HitEffectWidgetComponent))
	{
		Destroy();
		return;
	}

	HitEffectWidgetComponent->SetWidgetClass(InWidgetClass);
	HitEffectWidgetComponent->InitWidget();
}

void AMetropiaHitEffectActor::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(FallbackLifeSpan);
}
