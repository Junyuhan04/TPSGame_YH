#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Sound/SoundBase.h"
#include "Particles/ParticleSystem.h"
#include "EnemyCharacter.generated.h"

class UPawnSensingComponent;
class UWidgetComponent;

UCLASS()
class TPSSHOOTING_YH_API AEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	UWidgetComponent* HPBarWidgetComp;

	/** 체력 변경 시 WBP_EnemyHP의 프로그레스 바를 갱신할 이벤트 (블루프린트 구현) */
	UFUNCTION(BlueprintImplementableEvent, Category = "UI")
	void OnHPChanged(float HPPercent);
	
	
	// === 1. AI 시야 감지 컴포넌트 ===
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UPawnSensingComponent* PawnSensingComp;

	// === 2. 적 스탯 ===
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Stats")
	float MaxHP = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Stats")
	float CurrentHP;

	UPROPERTY(EditAnywhere, Category = "Combat|Stats")
	float FireDamage = 15.0f;

	UPROPERTY(EditAnywhere, Category = "Combat|Stats")
	float FireInterval = 1.5f; // 1.5초마다 발사

	UPROPERTY(EditAnywhere, Category = "Combat|Stats")
	float PatrolRadius = 1000.0f; // 주변 배회 반경

	// === 3. 사운드 & 이펙트 ===
	UPROPERTY(EditAnywhere, Category = "Combat|Effects")
	UParticleSystem* ImpactFireParticle;

	UPROPERTY(EditAnywhere, Category = "Combat|Effects")
	USoundBase* FireSound;

	// === 4. AI 내부 상태 관리 ===
	UPROPERTY()
	APawn* TargetPlayer;

	FTimerHandle PatrolTimerHandle;
	FTimerHandle FireTimerHandle;
	bool bIsDead = false;

	// 시야에 플레이어가 들어왔을 때 호출되는 함수
	UFUNCTION()
	void OnSeePawn(APawn* SeenPawn);

	void Patrol();
	void FireAtTarget();

public:
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;
};