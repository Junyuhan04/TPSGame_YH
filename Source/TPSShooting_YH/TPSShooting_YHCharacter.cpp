// Copyright Epic Games, Inc. All Rights Reserved.

#include "TPSShooting_YHCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "TPSShooting_YH.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DamageEvents.h"
#include "Particles/ParticleSystemComponent.h"

ATPSShooting_YHCharacter::ATPSShooting_YHCharacter()
{
	// Tick 활성화 (부드러운 줌 보간 및 반동 복귀용)
	PrimaryActorTick.bCanEverTick = true;

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// [1번 추가] 총기 메쉬 생성 및 캐릭터 오른손 소켓(hand_r)에 부착
	GunMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("GunMesh"));
	GunMesh->SetupAttachment(GetMesh(), TEXT("hand_r"));
}

void ATPSShooting_YHCharacter::BeginPlay()
{
	Super::BeginPlay();

	CurrentHP = MaxHP;
	CurrentAmmo = MaxAmmo;

	if (FollowCamera)
	{
		DefaultFOV = FollowCamera->FieldOfView;
	}
}

void ATPSShooting_YHCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (FollowCamera)
	{
		float TargetFOV = bIsZooming ? ZoomedFOV : DefaultFOV;
		float NewFOV = FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, ZoomInterpSpeed);
		FollowCamera->SetFieldOfView(NewFOV);

		// 스코프 전환 임계값 체크 (매 프레임 이벤트 호출 방지 디테일)
		bool bShouldShowScope = (NewFOV < 45.0f);
		if (bIsScopeActive != bShouldShowScope)
		{
			bIsScopeActive = bShouldShowScope;
			GetMesh()->SetOwnerNoSee(bIsScopeActive);
			if (GunMesh) GunMesh->SetOwnerNoSee(bIsScopeActive); // [1번 추가] 줌인 시 총기도 함께 숨김
			OnToggleScopeUI(bIsScopeActive);
		}
	}

	// [4번 추가] 사격 반동 부드럽게 복귀 (원래 에임 위치로 하강)
	if (TargetRecoilPitch > 0.0f)
	{
		const float RecoverStep = FMath::FInterpTo(0.0f, TargetRecoilPitch, DeltaTime, RecoilRecoverySpeed);
		AddControllerPitchInput(RecoverStep); // 양수(+)가 아래로 복귀
		TargetRecoilPitch -= RecoverStep;

		if (TargetRecoilPitch < 0.01f)
		{
			TargetRecoilPitch = 0.0f;
		}
	}
}

void ATPSShooting_YHCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATPSShooting_YHCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ATPSShooting_YHCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ATPSShooting_YHCharacter::Look);

		// 전투 액션 바인딩
		if (FireAction)
		{
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &ATPSShooting_YHCharacter::Fire);
		}
		if (ZoomAction)
		{
			EnhancedInputComponent->BindAction(ZoomAction, ETriggerEvent::Started, this, &ATPSShooting_YHCharacter::StartZoom);
			EnhancedInputComponent->BindAction(ZoomAction, ETriggerEvent::Completed, this, &ATPSShooting_YHCharacter::StopZoom);
		}
		if (ReloadAction)
		{
			EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &ATPSShooting_YHCharacter::Reload);
		}
	}
	else
	{
		UE_LOG(LogTPSShooting_YH, Error, TEXT("'%s' Failed to find an Enhanced Input component!"), *GetNameSafe(this));
	}
}

void ATPSShooting_YHCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
	DoMove(MovementVector.X, MovementVector.Y);
}

void ATPSShooting_YHCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void ATPSShooting_YHCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void ATPSShooting_YHCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ATPSShooting_YHCharacter::DoJumpStart()
{
	Jump();
}

void ATPSShooting_YHCharacter::DoJumpEnd()
{
	StopJumping();
}

void ATPSShooting_YHCharacter::StartZoom()
{
	bIsZooming = true;
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false; // 조준 중에는 게걸음(Strafe) 가능하게 전환
}

void ATPSShooting_YHCharacter::StopZoom()
{
	bIsZooming = false;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true; // 평소엔 이동 방향으로 회전
}

void ATPSShooting_YHCharacter::Reload()
{
	CurrentAmmo = MaxAmmo;
}

void ATPSShooting_YHCharacter::Fire()
{
	if (CurrentAmmo <= 0)
	{
		if (EmptyClipSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, EmptyClipSound, GetActorLocation());
		}
		return;
	}

	CurrentAmmo--;
	
	// 기존 총구 파티클이 있다면 즉시 제거 후 새로 생성
	StopMuzzleFlash();

	if (MuzzleFlashParticle && GunMesh)
	{
		ActiveMuzzlePSC = UGameplayStatics::SpawnEmitterAttached(
			MuzzleFlashParticle,
			GunMesh,
			TEXT("Muzzle"),
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget,
			false);

		GetWorldTimerManager().SetTimer(MuzzleTimerHandle, this, &ATPSShooting_YHCharacter::StopMuzzleFlash, 0.2f, false);
	}

	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, GetActorLocation());
	}

	if (FireMontage)
	{
		PlayAnimMontage(FireMontage);
	}

	// [4번 추가] 사격 카메라 반동 적용 (위로 튀고 좌우 미세 흔들림)
	const float RandomYaw = FMath::FRandRange(-HorizontalRecoilStrength, HorizontalRecoilStrength);
	AddControllerPitchInput(-VerticalRecoilStrength);
	AddControllerYawInput(RandomYaw);
	TargetRecoilPitch += VerticalRecoilStrength;

	if (!FollowCamera) return;

	FVector Start = FollowCamera->GetComponentLocation();
	FVector ForwardVector = FollowCamera->GetForwardVector();
	FVector End = Start + (ForwardVector * 15000.0f);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, Params))
	{
		// 맞은 표면의 수직 방향(ImpactNormal)으로 불 파티클 생성 후 0.3초 뒤 자동 소멸
		if (ImpactFireParticle)
		{
			FRotator SurfaceRotation = FRotationMatrix::MakeFromZ(HitResult.ImpactNormal).Rotator();
			if (UParticleSystemComponent* ImpactPSC = UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ImpactFireParticle, HitResult.ImpactPoint, SurfaceRotation))
			{
				FTimerHandle ImpactTimer;
				GetWorldTimerManager().SetTimer(ImpactTimer, FTimerDelegate::CreateWeakLambda(ImpactPSC, [ImpactPSC]()
				{
					if (IsValid(ImpactPSC)) ImpactPSC->DestroyComponent();
				}), 0.3f, false);
			}
		}

		// 피격 대상에게 데미지 전달 (헤드샷 판정 포함)
		if (AActor* HitActor = HitResult.GetActor())
		{
			float FinalDamage = WeaponDamage;

			// 맞은 스켈레톤 본(BoneName)이 머리(head)인지 확인
			if (HitResult.BoneName == TEXT("head") || HitResult.BoneName == TEXT("neck_01"))
			{
				FinalDamage *= HeadshotMultiplier;

				if (HeadshotSound)
				{
					UGameplayStatics::PlaySoundAtLocation(this, HeadshotSound, HitResult.ImpactPoint);
				}

				if (GEngine)
				{
					GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Red, FString::Printf(TEXT("HEADSHOT! (%.0f Damage)"), FinalDamage));
				}
			}

			UGameplayStatics::ApplyDamage(HitActor, FinalDamage, GetController(), this, UDamageType::StaticClass());
		}
	}
}

void ATPSShooting_YHCharacter::StopMuzzleFlash()
{
	if (ActiveMuzzlePSC)
	{
		ActiveMuzzlePSC->DeactivateSystem();
		ActiveMuzzlePSC->SetVisibility(false);
		ActiveMuzzlePSC->DestroyComponent();
		ActiveMuzzlePSC = nullptr;
	}
}

float ATPSShooting_YHCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	CurrentHP = FMath::Clamp(CurrentHP - ActualDamage, 0.0f, MaxHP);

	if (CurrentHP <= 0.0f)
	{
		GetMesh()->SetSimulatePhysics(true);
		GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			DisableInput(PC);
			PC->bShowMouseCursor = true;
			PC->SetInputMode(FInputModeUIOnly());
		}

		// 게임 오버 UI 호출
		OnGameOver();
	}

	return ActualDamage;
}

void ATPSShooting_YHCharacter::RestartLevel()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}

	// 현재 열린 레벨 이름을 그대로 다시 로드
	const FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(this);
	UGameplayStatics::OpenLevel(this, FName(*CurrentLevelName));
}