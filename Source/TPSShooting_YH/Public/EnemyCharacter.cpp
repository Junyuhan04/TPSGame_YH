#include "EnemyCharacter.h"
#include "Perception/PawnSensingComponent.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/DamageEvents.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Components/WidgetComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TPSShooting_YHCharacter.h"

AEnemyCharacter::AEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 300.0f;

	PawnSensingComp = CreateDefaultSubobject<UPawnSensingComponent>(TEXT("PawnSensingComp"));
	PawnSensingComp->SightRadius = 2000.0f; 
	PawnSensingComp->SetPeripheralVisionAngle(60.0f);

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	
	HPBarWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("HPBarWidgetComp"));
	HPBarWidgetComp->SetupAttachment(RootComponent);
	HPBarWidgetComp->SetRelativeLocation(FVector(0.0f, 0.0f, 115.0f));
	HPBarWidgetComp->SetWidgetSpace(EWidgetSpace::Screen);
	HPBarWidgetComp->SetDrawSize(FVector2D(120.0f, 15.0f)); 
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	CurrentHP = MaxHP;

	if (PawnSensingComp)
	{
		PawnSensingComp->OnSeePawn.AddDynamic(this, &AEnemyCharacter::OnSeePawn);
	}

	// 3초마다 랜덤 위치로 순찰 시작
	GetWorldTimerManager().SetTimer(PatrolTimerHandle, this, &AEnemyCharacter::Patrol, 3.0f, true, 0.5f);
}

void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsDead) return;

	if (TargetPlayer)
	{
		FRotator LookAtRot = UKismetMathLibrary::FindLookAtRotation(GetActorLocation(), TargetPlayer->GetActorLocation());
		FRotator TargetRot = FRotator(0.0f, LookAtRot.Yaw, 0.0f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), TargetRot, DeltaTime, 5.0f));

		// 플레이어가 너무 멀어지면(25m 이상) 타겟 해제하고 다시 순찰 모드로 복귀
		if (FVector::Dist(GetActorLocation(), TargetPlayer->GetActorLocation()) > 2500.0f)
		{
			TargetPlayer = nullptr;
			GetWorldTimerManager().ClearTimer(FireTimerHandle);
			GetWorldTimerManager().SetTimer(PatrolTimerHandle, this, &AEnemyCharacter::Patrol, 3.0f, true, 0.5f);
		}
	}
}

void AEnemyCharacter::Patrol()
{
	if (bIsDead || TargetPlayer) return;

	AAIController* AIC = Cast<AAIController>(GetController());
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());

	if (AIC && NavSys)
	{
		FNavLocation RandomPoint;
		if (NavSys->GetRandomReachablePointInRadius(GetActorLocation(), PatrolRadius, RandomPoint))
		{
			AIC->MoveToLocation(RandomPoint.Location);
		}
	}
}

void AEnemyCharacter::OnSeePawn(APawn* SeenPawn)
{
	if (bIsDead || !SeenPawn) return;

	if (SeenPawn->IsPlayerControlled() && TargetPlayer != SeenPawn)
	{
		TargetPlayer = SeenPawn;

		GetWorldTimerManager().ClearTimer(PatrolTimerHandle);
		if (AAIController* AIC = Cast<AAIController>(GetController()))
		{
			AIC->StopMovement();
		}

		GetWorldTimerManager().SetTimer(FireTimerHandle, this, &AEnemyCharacter::FireAtTarget, FireInterval, true, 0.5f);
	}
}

void AEnemyCharacter::FireAtTarget()
{
	if (bIsDead || !TargetPlayer) return;

	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, GetActorLocation());
	}

	FVector Start = GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);
	FVector End = TargetPlayer->GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);

	FVector ShootDir = (End - Start).GetSafeNormal();
	ShootDir = FMath::VRandCone(ShootDir, FMath::DegreesToRadians(4.0f));
	FVector TraceEnd = Start + (ShootDir * 3000.0f);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, TraceEnd, ECC_Visibility, Params))
	{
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

		if (AActor* HitActor = HitResult.GetActor())
		{
			UGameplayStatics::ApplyDamage(HitActor, FireDamage, GetController(), this, UDamageType::StaticClass());
		}
	}
}

float AEnemyCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead) return 0.0f;

	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	CurrentHP = FMath::Clamp(CurrentHP - ActualDamage, 0.0f, MaxHP);

	OnHPChanged(FMath::Clamp(CurrentHP / MaxHP, 0.0f, 1.0f));

	if (!TargetPlayer && DamageCauser)
	{
		if (APawn* InstigatorPawn = Cast<APawn>(DamageCauser))
		{
			OnSeePawn(InstigatorPawn);
		}
	}

	if (CurrentHP <= 0.0f)
	{
		bIsDead = true;
		GetWorldTimerManager().ClearAllTimersForObject(this);

		if (HPBarWidgetComp)
		{
			HPBarWidgetComp->SetVisibility(false);
		}

		if (AAIController* AIC = Cast<AAIController>(GetController()))
		{
			AIC->StopMovement();
		}

		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GetMesh()->SetSimulatePhysics(true);
		GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));

		SetLifeSpan(5.0f);
		
		TArray<AActor*> FoundEnemies;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemyCharacter::StaticClass(), FoundEnemies);

		int32 AliveCount = 0;
		for (AActor* Actor : FoundEnemies)
		{
			if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(Actor))
			{
				if (!Enemy->bIsDead)
				{
					AliveCount++;
				}
			}
		}

		// 적 다 잡으면 승리 
		if (AliveCount == 0)
		{
			if (ATPSShooting_YHCharacter* PlayerChar = Cast<ATPSShooting_YHCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
			{
				if (APlayerController* PC = Cast<APlayerController>(PlayerChar->GetController()))
				{
					PC->bShowMouseCursor = true;
					PC->SetInputMode(FInputModeUIOnly());
				}
				PlayerChar->OnGameClear();
			}
		}
	}

	return ActualDamage;
}