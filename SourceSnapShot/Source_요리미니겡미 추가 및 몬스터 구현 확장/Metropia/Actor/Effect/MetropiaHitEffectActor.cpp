/*
* [260714] 탄착 지점 피격 이펙트 위젯을 표시하는 월드 액터 신규 작성
* [260715] 위젯 소유 액터 명시 주입으로 애니 종료 파괴 경로 수정 (Outer 체인 무효 — InitWidget은 GameInstance outer)
* [260720] InitHitEffect가 재생 애니 이름을 함께 받아 위젯에 주입
* @date 2026-07-20
*/

#include "MetropiaHitEffectActor.h"

#include "Blueprint/UserWidget.h"
#include "Components/WidgetComponent.h"
#include "Metropia/UI/Battle/HitEffect/MetropiaHitEffectWidget.h"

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

void AMetropiaHitEffectActor::InitHitEffect(TSubclassOf<UUserWidget> InWidgetClass, FName InAnimationName)
{
	if (!InWidgetClass || !IsValid(HitEffectWidgetComponent))
	{
		Destroy();
		return;
	}

	HitEffectWidgetComponent->SetWidgetClass(InWidgetClass);
	HitEffectWidgetComponent->InitWidget();

	if (UMetropiaHitEffectWidget* HitEffectWidget = Cast<UMetropiaHitEffectWidget>(HitEffectWidgetComponent->GetUserWidgetObject()))
	{
		// NativeConstruct(최초 렌더) 이전에 애니 이름·소유 액터를 주입한다.
		HitEffectWidget->SetHitAnimationName(InAnimationName);
		HitEffectWidget->SetOwningHitEffectActor(this);
	}
}

void AMetropiaHitEffectActor::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(FallbackLifeSpan);
}
