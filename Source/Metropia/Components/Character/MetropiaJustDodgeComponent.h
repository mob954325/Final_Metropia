/*
 * [260919] KAN-724 저스트 회피 - 판정 창 컴포넌트 신규 작성
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MetropiaJustDodgeComponent.generated.h"

/**
 * @brief 적 하나가 열어 둔 저스트 판정 창.
 * @details 만료 시각을 함께 들고 있는 이유가 있다. 적이 창이 열린 채 죽거나 몽타주가 끊기면
 *          NotifyEnd가 오지 않는다. 그때 만료 시각이 없으면 창이 영원히 열린 채로 남는다.
 */
USTRUCT()
struct FMetropiaJustDodgeWindow
{
	GENERATED_BODY()

	// 이 창을 연 적. 죽으면 null이 되고 정리 대상이 된다.
	UPROPERTY()
	TWeakObjectPtr<AActor> Attacker = nullptr;

	// 이 시각(월드 초)이 지나면 닫힌 것으로 본다.
	float ExpireTimeSeconds = 0.f;
};

/**
 * @brief 저스트 회피가 가능한 순간인지 판정하는 컴포넌트. 플레이어에 붙는다. ( KAN-724 )
 * @authors : 이창진
 *
 * @details 적 몽타주의 UMetropiaAnimNotifyState_JustDodgeWindow가 구간의 시작과 끝에서
 *          OpenWindow / CloseWindow를 부른다. 구르기 어빌리티는 활성화 직후
 *          TryConsumeJustDodge를 한 번만 부른다.
 *
 *          이 컴포넌트는 연출도 보상도 모른다. "지금 저스트인가"만 답한다.
 *          그래야 보상이 바뀌어도 여기를 안 건드린다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class METROPIA_API UMetropiaJustDodgeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMetropiaJustDodgeComponent();

	/**
	 * 판정 창을 연다. 적 노티파이가 구간 시작에서 부른다.
	 * 공격자가 판정 거리 밖이면 아무것도 하지 않는다. 맵 반대편 공격에 저스트가 나면 안 된다.
	 * 같은 공격자의 창이 이미 있으면 만료 시각만 갱신한다.
	 */
	void OpenWindow(AActor* Attacker, float Duration, float MaxDistance);

	// 판정 창을 닫는다. 적 노티파이가 구간 끝에서 부른다.
	void CloseWindow(AActor* Attacker);

	/**
	 * 구르기가 시작될 때 한 번 부른다. 열린 창이 있으면 하나를 소비하고 true.
	 *
	 * 여러 창이 열려 있으면 만료가 가장 임박한 것을 소비한다. 가장 먼저 닿을 공격을
	 * 피한 것으로 보는 편이 자연스럽다.
	 * 소비하는 이유는, 한 번의 공격 예고에 저스트가 두 번 나면 보상이 두 배가 되기 때문이다.
	 */
	UFUNCTION(BlueprintCallable, Category="JustDodge")
	bool TryConsumeJustDodge();

	/**
	 * 지금 소비 가능한 저스트 판정 창이 열려 있는가. 소비하지 않고 조회만 한다.
	 * "지금 저스트 회피가 가능한 순간에만 켤 수 있는" 어빌리티의 CanActivateAbility에서 쓴다
	 * (예: KAN-747 뒤로가는 저스트 회피). TryConsumeJustDodge와 달리 창을 지우지 않는다 —
	 * CanActivateAbility가 여러 번 불려도(활성화가 끝내 실패해도) 창이 사라지면 안 된다.
	 */
	UFUNCTION(BlueprintCallable, Category="JustDodge")
	bool HasOpenWindow() const;

	// --- 월드 없이 테스트하기 위해 분리한 순수 함수들 ---

	// 아직 열려 있는가. 만료 시각과 같은 순간은 아직 열린 것으로 본다(경계에서 손해 보지 않게).
	static bool IsWindowOpen(float NowSeconds, float ExpireTimeSeconds);

	/**
	 * 만료됐거나 공격자가 사라진 창을 지운다. 지운 개수를 돌려준다.
	 * NotifyEnd에 의존하지 않고 여기서 정리하므로 창이 새는 경로가 없다.
	 */
	static int32 PruneExpiredWindows(TArray<FMetropiaJustDodgeWindow>& Windows, float NowSeconds);

	// 공격자가 판정 거리 안에 있는가. 높이는 무시한다. 아이소메트릭이라 Z가 제각각이다.
	static bool IsAttackerInRange(const FVector& Attacker, const FVector& Dodger, float MaxDistance);

	/**
	 * 이 공격자의 타격을 무시해야 하는가. 저스트로 흘린 바로 그 적인지 본다.
	 *
	 * 시간 기반 무적과 별개로 두는 이유가 있다. 적을 쏘면 히트스톱이 그 적을 늦춰
	 * 타격 시점이 뒤로 밀리는데, 무적 타이머는 게임 시간으로 돌아 먼저 만료될 수 있다.
	 * 그러면 분명히 저스트가 떴는데 맞는다. 공격자를 기억해 두면 타이밍과 무관하게 막힌다.
	 *
	 * 유예에 만료가 있는 이유는, 없으면 한 번 흘린 적의 공격을 영원히 무시하기 때문이다.
	 */
	UFUNCTION(BlueprintCallable, Category="JustDodge")
	bool IsDodgingAttacker(const AActor* Attacker) const;

	// 위 판단의 순수 함수 부분. 월드 없이 테스트하기 위해 분리했다.
	static bool ShouldIgnoreAttacker(const AActor* DodgedAttacker, const AActor* Attacker,
		float NowSeconds, float ExpireTimeSeconds);

	/**
	 * 소비할 창의 인덱스. 만료가 가장 임박한 것을 고른다. 가장 먼저 닿을 공격을 피한 것으로
	 * 보는 편이 자연스럽다. 비어 있으면 INDEX_NONE.
	 *
	 * TryConsumeJustDodge 안에 두지 않고 꺼낸 이유는, 월드 없이 검증하기 위해서다.
	 * "무조건 0번을 지운다"로 바뀌어도 컴파일이 되고 다른 테스트가 전부 통과한다.
	 */
	static int32 FindSoonestWindowIndex(const TArray<FMetropiaJustDodgeWindow>& Windows);

	/**
	 * 흘린 공격자의 타격을 무시해 주는 시간(초).
	 *
	 * 적의 공격 쿨다운(대부분 1.2초)보다 짧아야 한다. 길면 흘린 그 공격뿐 아니라
	 * 그 적의 다음 공격까지 먹어서 한 번의 저스트가 두 번을 막는다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="JustDodge", meta=(ClampMin="0.0"))
	float DodgedAttackerGraceDuration = 0.8f;

private:
	UPROPERTY()
	TArray<FMetropiaJustDodgeWindow> OpenWindows;

	// 마지막으로 흘린 공격자와 그 유예가 끝나는 시각. TryConsumeJustDodge가 채운다.
	UPROPERTY()
	TWeakObjectPtr<AActor> DodgedAttacker = nullptr;

	float DodgedAttackerExpireTimeSeconds = 0.f;
};
