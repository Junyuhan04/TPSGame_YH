// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Sound/SoundBase.h"
#include "Particles/ParticleSystem.h"
#include "TPSShooting_YHCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;

struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(config=Game)
class ATPSShooting_YHCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/** [1번 추가] 총기 메쉬 컴포넌트 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* GunMesh;


	/** MappingContext */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;


	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* MouseLookAction;

	/** 전투 입력 액션 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Combat", meta = (AllowPrivateAccess = "true"))
	UInputAction* FireAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Combat", meta = (AllowPrivateAccess = "true"))
	UInputAction* ZoomAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Combat", meta = (AllowPrivateAccess = "true"))
	UInputAction* ReloadAction;

public:
	ATPSShooting_YHCharacter();

protected:
	virtual void BeginPlay() override;
	void StopMuzzleFlash();
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoLook(float Yaw, float Pitch);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();

	/** 전투 및 줌 함수 */
	void Fire();
	void StartZoom();
	void StopZoom();
	void Reload();

	/** 스코프 UI 토글 이벤트 (블루프린트 구현) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat|UI")
	void OnToggleScopeUI(bool bShowScope);

public:
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
	                         class AController* EventInstigator, AActor* DamageCauser) override;

	/** 체력 및 탄약 상태 (UMG HUD 바인딩용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Stats")
	float MaxHP = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Stats")
	float CurrentHP = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Stats")
	int32 MaxAmmo = 5;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Stats")
	int32 CurrentAmmo = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Stats")
	float WeaponDamage = 50.0f;

	/** 스나이퍼 줌 설정 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Zoom")
	float ZoomedFOV = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Zoom")
	float ZoomInterpSpeed = 15.0f;

	/** 사운드 및 파티클 에셋 */
	UPROPERTY(EditAnywhere, Category = "Combat|Effects")
	USoundBase* FireSound;

	UPROPERTY(EditAnywhere, Category = "Combat|Effects")
	USoundBase* EmptyClipSound;

	UPROPERTY(EditAnywhere, Category = "Combat|Effects")
	UParticleSystem* ImpactFireParticle;

	/** [1번 추가] 총구 화염 파티클 */
	UPROPERTY(EditAnywhere, Category = "Combat|Effects")
	UParticleSystem* MuzzleFlashParticle;

	UPROPERTY(EditAnywhere, Category = "Combat|Effects")
	UAnimMontage* FireMontage;

private:
	UPROPERTY()
	class UParticleSystemComponent* ActiveMuzzlePSC = nullptr;

	FTimerHandle MuzzleTimerHandle;
	
	float DefaultFOV = 90.0f;
	bool bIsZooming = false;
	bool bIsScopeActive = false;

public:
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	/** 게임 오버 시 블루프린트에서 결과 UI를 띄우는 이벤트 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat|UI")
	void OnGameOver();

	/** 게임 클리어 시 블루프린트에서 결과 UI를 띄우는 이벤트 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat|UI")
	void OnGameClear();

	/** UI 버튼 클릭 시 현재 레벨을 재시작하는 함수 */
	UFUNCTION(BlueprintCallable, Category = "Combat|Flow")
	void RestartLevel();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Recoil")
	float VerticalRecoilStrength = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Recoil")
	float HorizontalRecoilStrength = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Recoil")
	float RecoilRecoverySpeed = 8.0f;

	/* 헤드샷 데미지 배율 (기본 2.0배 = 100 데미지 한 방 컷) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Stats")
	float HeadshotMultiplier = 2.0f;

	/** [2번 추가] 헤드샷 명중 시 재생할 치명타 사운드 (비워두면 일반 타격 처리) */
	UPROPERTY(EditAnywhere, Category = "Combat|Effects")
	USoundBase* HeadshotSound;

private:
	/** 현재 누적된 반동량 (복귀 보간용) */
	float TargetRecoilPitch = 0.0f;
	float CurrentRecoilPitch = 0.0f;
};

