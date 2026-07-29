// Fill out your copyright notice in the Description page of Project Settings.


#include "Enemy/Enemy.h"
#include "AIController.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "Perception/PawnSensingComponent.h"
#include "Components/AttributeComponent.h"
#include "BrainComponent.h"
#include "HUD/HealthBarComponent.h"
#include "Items/Weapons/Weapon.h"
#include "Items/Soul.h"
#include "FireBall/FireballProjectile.h" // [FIX] Added to configure spawned fireballs
#include "DrawDebugHelpers.h"          // === DEBUG: untuk DrawDebugSphere ===
#include "Kismet/GameplayStatics.h"    // === DEBUG: untuk GetPlayerPawn ===


AEnemy::AEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	GetMesh()->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	GetMesh()->SetGenerateOverlapEvents(true);
	

	HealthBarWidget = CreateDefaultSubobject<UHealthBarComponent>(TEXT("HealthBar"));
	HealthBarWidget->SetupAttachment(GetRootComponent());

	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	PawnSensing = CreateDefaultSubobject<UPawnSensingComponent>(TEXT("PawnSensing"));
	PawnSensing->SightRadius = 4000.f;
	PawnSensing->SetPeripheralVisionAngle(45.f);
}

void AEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 1. Cek Kematian (Prioritas Tertinggi)
	// Jika mati, hentikan semua proses (baik FSM maupun BT)
	if (IsDead()) return;

	// 2. SAKLAR PENGAMAN (Behavior Tree Switch) 🛡️
	// Jika opsi ini dicentang di Blueprint, kita matikan logika FSM di bawah.
	// Biarkan AI Controller & Behavior Tree yang mengendalikan musuh sepenuhnya.
	if (bUseBehaviorTree)
	{
		return; // STOP! Jangan lanjut ke kode FSM di bawah.
	}

	// =================================================================
	// 3. LOGIKA FSM LAMA (Hanya jalan jika bUseBehaviorTree = FALSE)
	// =================================================================

	if (EnemyState > EEnemyState::EES_Patrolling)
	{
		CheckCombatTarget();
	}
	else
	{
		CheckPatrolTarget();
	}

	// =================================================================
	// === DEBUG TESTING: Visualisasi Radius & Jarak (hapus setelah selesai) ===
	// =================================================================
	if (bShowDebug)
	{
		const FVector EnemyLoc = GetActorLocation();

		// --- Sphere 1: CombatRadius (MERAH) = batas musuh berhenti mengejar ---
		DrawDebugSphere(
			GetWorld(),
			EnemyLoc,
			(float)CombatRadius,
			24,               // jumlah segmen lingkaran
			FColor::Red,
			false,            // bPersistentLines = false → terhapus setiap frame
			-1.f,             // LifeTime -1 = ikuti frame
			0,
			3.f               // ketebalan garis
		);

		// --- Sphere 2: AttackRadius (ORANGE) = jarak musuh mulai menyerang ---
		DrawDebugSphere(
			GetWorld(),
			EnemyLoc,
			(float)AttackRadius,
			24,
			FColor::Orange,
			false,
			-1.f,
			0,
			3.f
		);

		// --- Label nama musuh di atas sphere ---
		DrawDebugString(
			GetWorld(),
			EnemyLoc + FVector(0.f, 0.f, 120.f),
			FString::Printf(TEXT("%s"), *GetName()),
			nullptr,
			FColor::White,
			0.f
		);

		// --- Jarak realtime ke pemain (di layar HUD) ---
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
		if (PlayerPawn)
		{
			const float DistToPlayer = FVector::Dist(EnemyLoc, PlayerPawn->GetActorLocation());

			// Warna label jarak berubah sesuai zona
			FColor DistColor = FColor::Green;   // Luar CombatRadius = aman
			FString ZoneLabel = TEXT("[LUAR RADIUS]");

			if (DistToPlayer <= AttackRadius)
			{
				DistColor = FColor::Red;
				ZoneLabel = TEXT("[ZONA SERANG]");
			}
			else if (DistToPlayer <= CombatRadius)
			{
				DistColor = FColor::Yellow;
				ZoneLabel = TEXT("[ZONA KEJAR]");
			}

			// Tampilkan di layar (key unik per musuh agar tidak tumpang tindih)
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(
					(uint64)GetUniqueID() + 2000, 0.f, DistColor,
					FString::Printf(
						TEXT("%s | Jarak: %.0f cm | CombatR: %.0f | AttackR: %.0f | %s"),
						*GetName(), DistToPlayer, CombatRadius, AttackRadius, *ZoneLabel
					)
				);
			}

			// Garis dari musuh ke pemain (warna sama dengan zona)
			DrawDebugLine(
				GetWorld(),
				EnemyLoc,
				PlayerPawn->GetActorLocation(),
				DistColor,
				false,
				-1.f,
				0,
				2.f
			);
		}
	}
	// === AKHIR DEBUG ===
}

float AEnemy::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	HandleDamage(DamageAmount);

	// [FIX] Cek null dulu sebelum akses EventInstigator
	// Kalau fireball tidak punya controller valid, baris ini bisa crash
	if (EventInstigator)
	{
		CombatTarget = EventInstigator->GetPawn();
	}

	if (IsInsideAttackRadius())
	{
		EnemyState = EEnemyState::EES_Attacking;
	}
	else if (IsOutsideAttackRadius())
	{
		ChaseTarget();
	}
	
	return DamageAmount;
}

void AEnemy::Destroyed()
{
	if (EquippedWeapon)
	{
		EquippedWeapon->Destroy();
	}
}

AActor* AEnemy::GetNextPatrolTarget()
{
	// Panggil fungsi lama Anda
	AActor* NewTarget = ChoosePatrolTarget();

	// Update target saat ini
	PatrolTarget = NewTarget;

	return NewTarget;
}

void AEnemy::GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter)
{
	Super::GetHit_Implementation(ImpactPoint, Hitter);
	if (!IsDead()) ShowHealthBar();
	ClearPatrolTimer();
	ClearAttackTimer();
	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);

	StopAttackMontage();
	if (IsInsideAttackRadius())
	{
		if (!IsDead()) StartAttackTimer();
	}
}

void AEnemy::BeginPlay()
{
	Super::BeginPlay();

	SpawnLocation = GetActorLocation();

	if (PawnSensing) PawnSensing->OnSeePawn.AddDynamic(this, &AEnemy::PawnSeen);
	InitializeEnemy();
	Tags.Add(FName("Enemy"));

	UHealthBarComponent* HBComp = FindComponentByClass<UHealthBarComponent>();
	if (HBComp)
	{
		HBComp->SetEnemyDisplayName(EnemyDisplayName);
	}
}

void AEnemy::Die_Implementation()
{
	Super::Die_Implementation();

	EnemyState = EEnemyState::EES_Dead;
	ClearAttackTimer();
	HideHealthBar();
	DisableCapsule();
	SetLifeSpan(DeathLifeSpan);
	GetCharacterMovement()->bOrientRotationToMovement = false;
	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);
	SpawnSoul();

	// === DEBUG TESTING (hapus setelah selesai pengujian) ===
	if (GEngine)
		GEngine->AddOnScreenDebugMessage(
			(uint64)GetUniqueID(), 5.f, FColor::Cyan,
			FString::Printf(TEXT("[%s] STATE: DEAD"), *GetName()));

	// === PERBAIKAN AMAN UNTUK SEMUA TIPE ENEMY ===
	if (EnemyController)
	{
		// Kita minta komponen otaknya (BrainComponent)
		UBrainComponent* Brain = EnemyController->GetBrainComponent();

		// Cek: Apakah dia punya otak? (Behavior Tree Enemy = Punya, Full C++ = Mungkin Tidak)
		if (Brain)
		{
			// Hanya matikan jika Brain ada!
			Brain->StopLogic("Dead");
		}
	}
}


void AEnemy::SpawnSoul()
{
	UWorld* World = GetWorld();
	if (World && SoulClass && Attributes)
	{
		// GANTI NAMA DARI 'SpawnLocation' JADI 'SoulSpawnLocation'
		const FVector SoulSpawnLocation = GetActorLocation() + FVector(0.f, 0.f, 125.f);

		// Gunakan nama baru di sini
		ASoul* SpawnedSoul = World->SpawnActor<ASoul>(SoulClass, SoulSpawnLocation, GetActorRotation());

		if (SpawnedSoul)
		{
			SpawnedSoul->SetSouls(Attributes->GetSouls());
			SpawnedSoul->SetOwner(this);
		}
	}
}

void AEnemy::Attack()
{
	Super::Attack();
	if (CombatTarget == nullptr) return;

	EnemyState = EEnemyState::EES_Engaged;
	PlayAttackMontage();
}

bool AEnemy::CanAttack()
{
	bool bCanAttack =
		IsInsideAttackRadius() &&
		!IsAttacking() &&
		!IsEngaged() &&
		!IsDead();
	return bCanAttack;
}

void AEnemy::AttackEnd()
{
	EnemyState = EEnemyState::EES_NoState;
	CheckCombatTarget();
}

void AEnemy::HandleDamage(float DamageAmount)
{
	Super::HandleDamage(DamageAmount);

	if (Attributes && HealthBarWidget)
	{
		HealthBarWidget->SetHealthPercent(Attributes->GetHealthPercent());
	}
}

void AEnemy::InitializeEnemy()
{
	EnemyController = Cast<AAIController>(GetController());
	HideHealthBar();
	MoveToTarget(PatrolTarget);
	SpawnDefaultWeapon();
}

void AEnemy::CheckPatrolTarget()
{
	if (InTargetRange(PatrolTarget, PatrolRadius))
	{
		PatrolTarget = ChoosePatrolTarget();
		const float WaitTime = FMath::RandRange(PatrolWaitMin, PatrolWaitMax);
		GetWorldTimerManager().SetTimer(PatrolTimer, this, &AEnemy::PatrolTimerFinished, WaitTime);
	}
}

void AEnemy::CheckCombatTarget()
{
	if (IsOutsideCombatRadius())
	{
		ClearAttackTimer();
		LoseInterest();
		if (!IsEngaged()) StartPatrolling();
	}
	else if (IsOutsideAttackRadius() && !IsChasing())
	{
		ClearAttackTimer();
		if (!IsEngaged()) ChaseTarget();
	}
	else if (CanAttack())
	{
		StartAttackTimer();
	}
}

void AEnemy::PatrolTimerFinished()
{
	MoveToTarget(PatrolTarget);
}

void AEnemy::HideHealthBar()
{
	if (HealthBarWidget)
	{
		HealthBarWidget->SetVisibility(false);
	}
}

void AEnemy::ShowHealthBar()
{
	if (HealthBarWidget)
	{
		HealthBarWidget->SetVisibility(true);
	}
}

void AEnemy::LoseInterest()
{
	CombatTarget = nullptr;
	HideHealthBar();
}

void AEnemy::StartPatrolling()
{
	EnemyState = EEnemyState::EES_Patrolling;
	GetCharacterMovement()->MaxWalkSpeed = PatrollingSpeed;
	MoveToTarget(PatrolTarget);

	// === DEBUG TESTING (hapus setelah selesai pengujian) ===
	if (GEngine)
		GEngine->AddOnScreenDebugMessage(
			(uint64)GetUniqueID(), 3.f, FColor::Green,
			FString::Printf(TEXT("[%s] STATE: PATROLLING"), *GetName()));
}

void AEnemy::ChaseTarget()
{
	EnemyState = EEnemyState::EES_Chasing;
	GetCharacterMovement()->MaxWalkSpeed = ChasingSpeed;
	MoveToTarget(CombatTarget);

	// === DEBUG TESTING (hapus setelah selesai pengujian) ===
	if (GEngine)
		GEngine->AddOnScreenDebugMessage(
			(uint64)GetUniqueID(), 3.f, FColor::Yellow,
			FString::Printf(TEXT("[%s] STATE: CHASING"), *GetName()));
}

bool AEnemy::IsOutsideCombatRadius()
{
	return !InTargetRange(CombatTarget, CombatRadius);
}

bool AEnemy::IsOutsideAttackRadius()
{
	return !InTargetRange(CombatTarget, AttackRadius);
}

bool AEnemy::IsInsideAttackRadius()
{
	return InTargetRange(CombatTarget, AttackRadius);
}

bool AEnemy::IsChasing()
{
	return EnemyState == EEnemyState::EES_Chasing;
}

void AEnemy::RangedAttack()
{
	if (RangedAttackMontage)
	{
		PlayMontageSection(RangedAttackMontage, FName("Attack1"));

		// 1. Set ActionState (Untuk BaseCharacter & Behavior Tree)
		ActionState = EActionState::EAS_Attacking;

		// 2. Set EnemyState (Untuk jaga-jaga jika ada logika C++ lama yang ikut jalan)
		EnemyState = EEnemyState::EES_Attacking;
	}
}

void AEnemy::SpawnRangedProjectile()
{
	if (RangedProjectileClass)
	{
		const FVector SpawnLoc = GetMesh()->GetSocketLocation(RangedAttackSocketName);
		FRotator SpawnRot = GetActorRotation();

		// Auto-aim sedikit ke arah target (jika ada)
		if (CombatTarget)
		{
			const FVector TargetLoc = CombatTarget->GetActorLocation();
			// Hitung rotasi dari busur ke target
			SpawnRot = (TargetLoc - SpawnLoc).Rotation();
		}

		FActorSpawnParameters Params;
		Params.Owner = this; // Set Owner ke Enemy ini (agar projectile ignore owner)
		Params.Instigator = this;

		AActor* SpawnedProjectile = GetWorld()->SpawnActor<AActor>(RangedProjectileClass, SpawnLoc, SpawnRot, Params);
		
		// [FIX BOSS] Jika projectile yang di-spawn adalah tipe Fireball, pastikan statusnya adalah milik musuh
		if (AFireballProjectile* Fireball = Cast<AFireballProjectile>(SpawnedProjectile))
		{
			Fireball->bIsEnemyProjectile = true;
		}
	}
}

bool AEnemy::IsAttacking() const
{
	// Kita prioritaskan ActionState karena BaseCharacter menggunakannya
	return (ActionState == EActionState::EAS_Attacking) || (EnemyState == EEnemyState::EES_Attacking);
}

//bool AEnemy::IsAttacking()
//{
//	return EnemyState == EEnemyState::EES_Attacking;
//}

bool AEnemy::IsDead()
{
	return EnemyState == EEnemyState::EES_Dead;
}

bool AEnemy::IsEngaged()
{
	return EnemyState == EEnemyState::EES_Engaged;
}

void AEnemy::ClearPatrolTimer()
{
	GetWorldTimerManager().ClearTimer(PatrolTimer);
}

void AEnemy::StartAttackTimer()
{
	EnemyState = EEnemyState::EES_Attacking;
	const float AttackTime = FMath::RandRange(AttckMin, AttackMax);
	GetWorldTimerManager().SetTimer(AttackTimer, this, &AEnemy::Attack, AttackTime);

	// === DEBUG TESTING (hapus setelah selesai pengujian) ===
	if (GEngine)
		GEngine->AddOnScreenDebugMessage(
			(uint64)GetUniqueID(), 3.f, FColor::Red,
			FString::Printf(TEXT("[%s] STATE: ATTACKING"), *GetName()));
}

void AEnemy::ClearAttackTimer()
{
	GetWorldTimerManager().ClearTimer(AttackTimer);
}

bool AEnemy::InTargetRange(AActor* Target, double Radius)
{
	if (Target == nullptr) return false;
	const double DistanceToTarget = (Target->GetActorLocation() - GetActorLocation()).Size();
	return DistanceToTarget <= Radius;
}

void AEnemy::MoveToTarget(AActor* Target)
{
	if (EnemyController == nullptr || Target == nullptr) return;
	FAIMoveRequest MoveRequest;
	MoveRequest.SetGoalActor(Target);
	MoveRequest.SetAcceptanceRadius(AcceptanceRadius);
	EnemyController->MoveTo(MoveRequest);
}

AActor* AEnemy::ChoosePatrolTarget()
{
	TArray<AActor*> ValidTargets;
	for (AActor* Target : PatrolTargets)
	{
		if (Target != PatrolTarget)
		{
			ValidTargets.AddUnique(Target);
		}
	}

	const int32 NumPatrolTargets = ValidTargets.Num();
	if (NumPatrolTargets > 0)
	{
		const int32 TargetSelection = FMath::RandRange(0, NumPatrolTargets - 1);
		return ValidTargets[TargetSelection];
	}
	return nullptr;
}

void AEnemy::SetupSpawnedPatrol(TArray<AActor*> Points)
{
	PatrolTargets = Points;
	if (PatrolTargets.Num() > 0)
	{
		PatrolTarget = PatrolTargets[FMath::RandRange(0, PatrolTargets.Num() - 1)];
		// Paksa AI untuk mulai jalan, karena saat BeginPlay tadi belum punya target
		StartPatrolling();
	}
}

void AEnemy::SpawnDefaultWeapon()
{
	UWorld* World = GetWorld();
	if (World && WeaponClass)
	{
		AWeapon* DefaultWeapon = World->SpawnActor<AWeapon>(WeaponClass);
		DefaultWeapon->Equip(GetMesh(), FName("WeaponSocket"), this, this);
		EquippedWeapon = DefaultWeapon;
	}
}

void AEnemy::PawnSeen(APawn* SeenPawn)
{
	const bool bShouldChaseTarget =
		EnemyState != EEnemyState::EES_Dead &&
		EnemyState != EEnemyState::EES_Chasing &&
		EnemyState < EEnemyState::EES_Attacking &&
		SeenPawn->ActorHasTag(FName("EngageableTarget"));

	if (bShouldChaseTarget)
	{
		// === DEBUG TESTING (hapus setelah selesai pengujian) ===
		if (GEngine)
			GEngine->AddOnScreenDebugMessage(
				(uint64)GetUniqueID() + 1000, 3.f, FColor::Orange,
				FString::Printf(TEXT("[%s] DETEKSI: Pemain Terlihat! (OnSeePawn)"), *GetName()));

		CombatTarget = SeenPawn;
		ClearPatrolTimer();
		ChaseTarget();
	}
}