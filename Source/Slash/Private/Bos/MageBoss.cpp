// Fill out your copyright notice in the Description page of Project Settings.


#include "Bos/MageBoss.h"
#include "Bos/MageBossAIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "FireBall/FireballProjectile.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "Components/SphereComponent.h"
#include "Components/AttributeComponent.h"
#include "NavigationSystem.h" // Perlu untuk UNavigationSystemV1
#include "NiagaraFunctionLibrary.h" // Perlu untuk Niagara
#include "GameFramework/Character.h" // Untuk ACharacter (jika tidak di-include via BaseCharacter)
#include "GameFramework/Controller.h" // Untuk GetController()
#include "Kismet/KismetSystemLibrary.h" // Untuk UKismetSystemLibrary::SphereOverlapActors
#include "GameFramework/DamageType.h" // Untuk UDamageType (jika tidak di-include di tempat lain)
#include "NiagaraComponent.h"
#include "Components/BoxComponent.h"
#include "Items/EndGameItem.h"
#include "Components/CapsuleComponent.h" // Pastikan ada ini
#include "GameFramework/CharacterMovementComponent.h" // Dan ini
#include "BrainComponent.h"


AMageBoss::AMageBoss()
{
	PrimaryActorTick.bCanEverTick = true;

	AIControllerClass = AMageBossAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCharacterMovement()->MaxWalkSpeed = 0.f;

	// === UPDATE SETTINGAN DISINI ===

	// 1. Cooldown Teleport jadi 10 detik
	TeleportCooldown = 10.f;

	// 2. Jarak serangan Fireball jadi SANGAT JAUH (misal 50.000 unit)
	// Ini membuat dia bisa nembak dari ujung map sekalipun
	MageAttackRange = 50000.f;

	// Settingan default lainnya
	bCanPerformMageAttack = true;
	bIsAttacking = false;
	bCanTeleport = true;
	bCanPerformAreaAttack = true;
	bIsChannelingAreaAttack = false;
}

void AMageBoss::BeginPlay()
{
	Super::BeginPlay();

	// Boss langsung aktif sejak awal
	// InitialSpawnLocation = GetActorLocation(); // Tidak diperlukan lagi
	SetActorHiddenInGame(false); // Pastikan boss terlihat
	SetActorEnableCollision(true); // Pastikan kolisi aktif

	if (AMageBossAIController* AICont = Cast<AMageBossAIController>(GetController()))
	{
		AICont->StopMovement();
		AICont->ClearAIFocus();
		AICont->SetAIState(EStateBos::MBAIS_Idle); // Langsung ke Idle atau Chasing
		AICont->SetAIControllerTickEnabled(true); // <<< AKTIFKAN TICK AI CONTROLLER DI AWAL
		AICont->MakeDecision(); // <<< Langsung mulai membuat keputusan
	}

	UGameplayStatics::GetAllActorsWithTag(this, FName("BossTeleportSpot"), TeleportSpots);

	if (TeleportSpots.Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("MageBoss: NO Teleport Spots found! Check Level Tags."));
	}
}

void AMageBoss::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AMageBoss::GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter)
{
	Super::GetHit_Implementation(ImpactPoint, Hitter); // Jalankan logika hit normal (suara/darah)

	// Logika tambahan: Teleport jika memungkinkan
	if (IsAlive() && bCanTeleport)
	{
		Teleport();
	}
}

void AMageBoss::StartPlayerOutOfNavMeshTimer()
{
	GetWorldTimerManager().SetTimer(
		PlayerOutOfNavMeshTimerHandle,
		this,
		&AMageBoss::HandlePlayerOutOfNavMesh,
		PlayerOutOfNavMeshDuration,
		false // Tidak looping
	);
	UE_LOG(LogTemp, Warning, TEXT("MageBoss: Player Out of NavMesh timer started."));
}

void AMageBoss::ResetPlayerOutOfNavMeshTimer()
{
	GetWorldTimerManager().ClearTimer(PlayerOutOfNavMeshTimerHandle);
	UE_LOG(LogTemp, Warning, TEXT("MageBoss: Player Out of NavMesh timer reset/cleared."));
}

void AMageBoss::HandlePlayerOutOfNavMesh()
{
	UE_LOG(LogTemp, Warning, TEXT("MageBoss: Player has been out of NavMesh for too long. Resetting encounter."));
	ResetBossEncounter();
}

void AMageBoss::ResetBossEncounter()
{
	// Stop gerakan boss
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
	}
	if (AMageBossAIController* AICont = Cast<AMageBossAIController>(GetController()))
	{
		AICont->StopMovement();
		AICont->ClearAIFocus();
		AICont->SetAIState(EStateBos::MBAIS_Idle); // Setelah reset, kembali ke Idle/awal
	}

	// Reset posisi dan rotasi boss ke InitialSpawnLocation (jika boss di-spawn dari awal)
	// Jika boss selalu ada di level, ini bisa diatur manual di editor.
	SetActorLocation(GetActorLocation()); // Kembali ke posisi saat ini, atau posisi tertentu
	SetActorRotation(FRotator::ZeroRotator);

	// Pastikan boss terlihat dan kolisi aktif
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);

	// Reset kesehatan boss
	if (Attributes)
	{
		Attributes->SetHealthBos(Attributes->GetMaxHealth()); // Gunakan SetHealth yang sudah ada
	}

	if (AMageBossAIController* AICont = Cast<AMageBossAIController>(GetController()))
	{
		AICont->SetAIControllerTickEnabled(true); // Pastikan Tick AI Controller aktif setelah reset
		AICont->MakeDecision(); // Langsung buat keputusan baru
	}

	// Reset semua cooldown skill boss
	bCanPerformMageAttack = true;
	GetWorldTimerManager().ClearTimer(MageAttackCooldownTimerHandle);

	bCanTeleport = true;
	GetWorldTimerManager().ClearTimer(TeleportCooldownTimerHandle);

	bCanPerformAreaAttack = true;
	GetWorldTimerManager().ClearTimer(AreaAttackCooldownTimerHandle);
	GetWorldTimerManager().ClearTimer(AreaAttackChannelTimerHandle);

	// bIsEncounterActive = false; // Tidak diperlukan lagi tanpa encounter trigger

	// EncounterTriggerVolume tidak ada lagi, tidak perlu diaktifkan kembali.
	UE_LOG(LogTemp, Warning, TEXT("MageBoss: Boss reset to initial state."));
}

bool AMageBoss::IsAttackReady() const
{
	return bCanPerformMageAttack && !bIsAttacking && !bIsChannelingAreaAttack; // Tambah cek channeling
}

void AMageBoss::PerformMageAttack()
{

	if (!bCanPerformMageAttack || bIsAttacking)
	{
		UE_LOG(LogTemp, Warning, TEXT("MageBoss: Attack on cooldown or already attacking."));
		return;
	}

	// === PERBAIKAN: Hentikan gerakan saat serangan dimulai ===
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
		UE_LOG(LogTemp, Warning, TEXT("MageBoss: Stopped movement for attack."));
	}
	// ======================================================

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && AttackMontage)
	{
		bIsAttacking = true;
		AnimInstance->OnMontageEnded.RemoveDynamic(this, &AMageBoss::OnMageAttackMontageEnded);
		AnimInstance->OnMontageEnded.AddDynamic(this, &AMageBoss::OnMageAttackMontageEnded);
		AnimInstance->Montage_Play(AttackMontage, 1.0f);

		bCanPerformMageAttack = false;
		GetWorldTimerManager().SetTimer(
			MageAttackCooldownTimerHandle,
			this,
			&AMageBoss::ResetMageAttackCooldown,
			MageAttackCooldown,
			false
		);
		UE_LOG(LogTemp, Warning, TEXT("Mage Boss: Performing Mage Attack and starting cooldown."));
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("MageBoss: Attack Montage or AnimInstance is NULL, cannot perform attack."));
		AMageBossAIController* AIController = Cast<AMageBossAIController>(GetController());
		if (IsValid(AIController))
		{
			AIController->MakeDecision(); // Go back to decision if attack fails to start
		}
	}
}

// === PERBAIKAN: Implementasi OnMageAttackMontageEnded dengan tanda tangan yang benar ===
void AMageBoss::OnMageAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	UE_LOG(LogTemp, Warning, TEXT("MageBoss: OnMageAttackMontageEnded triggered. Spawning projectile."));

	bIsAttacking = false; // Reset attack flag

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance)
	{
		AnimInstance->OnMontageEnded.RemoveDynamic(this, &AMageBoss::OnMageAttackMontageEnded); // Clean up delegate
	}

	if (BossProjectileClass)
	{
		UWorld* World = GetWorld();
		if (World)
		{
			// --- BAGIAN YANG DIPERBAIKI ---
			// Ganti 'SpawnLocation' menjadi 'ProjectileSpawnLoc' atau nama unik lainnya
			FVector ProjectileSpawnLoc = GetMesh()->GetSocketLocation(ProjectileSpawnSocket);

			FRotator SpawnRotation = FRotator::ZeroRotator;
			if (CombatTarget)
			{
				// Gunakan variabel baru 'ProjectileSpawnLoc' di sini
				SpawnRotation = UKismetMathLibrary::FindLookAtRotation(ProjectileSpawnLoc, CombatTarget->GetActorLocation());
			}
			else {
				SpawnRotation = GetActorRotation();
			}

			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
			SpawnParams.Instigator = GetInstigator();

			AFireballProjectile* SpawnedProjectile = World->SpawnActor<AFireballProjectile>(
				BossProjectileClass,
				ProjectileSpawnLoc, // Gunakan variabel baru di sini
				SpawnRotation,
				SpawnParams
			);
			if (SpawnedProjectile)
			{
				SpawnedProjectile->Damage = MageAttackDamage;
				// [FIX BOSS] Garansi 100% bahwa fireball ini milik musuh
				SpawnedProjectile->bIsEnemyProjectile = true;

				if (IsValid(SpawnedProjectile->GetSphere()))
				{
					SpawnedProjectile->GetSphere()->IgnoreActorWhenMoving(this, true);
				}
				UE_LOG(LogTemp, Warning, TEXT("Mage Boss Fired Projectile with damage: %.2f!"), MageAttackDamage);
			}
			else {
				UE_LOG(LogTemp, Error, TEXT("MageBoss: Failed to spawn projectile."));
			}
		}
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("MageBoss: BossProjectileClass is NULL. Cannot spawn projectile."));
	}

	AMageBossAIController* AIController = Cast<AMageBossAIController>(GetController());
	if (IsValid(AIController))
	{
		AIController->MakeDecision(); // Memicu AI untuk membuat keputusan baru
		UE_LOG(LogTemp, Warning, TEXT("Mage Boss: Attack montage ended, triggering AI decision."));
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("Mage Boss: AI Controller is NULL after attack montage ended."));
	}
}

void AMageBoss::ResetMageAttackCooldown()
{
	bCanPerformMageAttack = true;
	GetWorldTimerManager().ClearTimer(MageAttackCooldownTimerHandle);
	UE_LOG(LogTemp, Warning, TEXT("Mage Boss attack cooldown reset. Ready to attack again."));
}

void AMageBoss::ResetTeleportCooldown()
{
	bCanTeleport = true;
	GetWorldTimerManager().ClearTimer(TeleportCooldownTimerHandle);
	UE_LOG(LogTemp, Warning, TEXT("MageBoss: Teleport cooldown reset."));
}

void AMageBoss::PerformAreaAttackSkill()
{
	if (!bCanPerformAreaAttack || bIsAttacking || bIsChannelingAreaAttack)
	{
		UE_LOG(LogTemp, Warning, TEXT("MageBoss: Area Attack on cooldown, already attacking, or already channeling."));
		return;
	}

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
	}

	bIsChannelingAreaAttack = true;
	bIsAttacking = true;

	UWorld* World = GetWorld();
	if (!World) return;

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
	ACharacter* PlayerCharacter = PlayerController ? PlayerController->GetCharacter() : nullptr;
	if (!PlayerCharacter) return;

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSys) return;

	AreaAttackTargetLocations.Empty();

	// Target 1: Lokasi Pemain Saat Ini
	FVector PlayerLocation = PlayerCharacter->GetActorLocation();
	FNavLocation NavPlayerLoc;
	if (NavSys->ProjectPointToNavigation(PlayerLocation, NavPlayerLoc, FVector(500.f)))
	{
		AreaAttackTargetLocations.Add(NavPlayerLoc.Location);
		UE_LOG(LogTemp, Warning, TEXT("MageBoss: Area Target 1 (Player Location): %s"), *NavPlayerLoc.Location.ToString());
	}
	else
	{
		AreaAttackTargetLocations.Add(PlayerLocation);
		UE_LOG(LogTemp, Warning, TEXT("MageBoss: Area Target 1 (Player Location - Fallback): %s"), *PlayerLocation.ToString());
	}

	// Target 2 & 3: Lokasi Random di Dekat Pemain
	float RandomRadius = 500.f;
	int32 MaxAttempts = 10;

	for (int i = 0; i < 2; ++i)
	{
		FVector RandomPoint;
		FNavLocation NavRandomLoc;
		bool bFound = false;

		for (int j = 0; j < MaxAttempts; ++j)
		{
			FRotator RandomYawRotation = FRotator(0.f, FMath::RandRange(0.f, 360.f), 0.f);
			FVector Dir = RandomYawRotation.Vector();
			Dir.Z = 0.f; 
			Dir.Normalize();

			RandomPoint = PlayerCharacter->GetActorLocation() + Dir * FMath::RandRange(100.f, RandomRadius);

			if (NavSys->ProjectPointToNavigation(RandomPoint, NavRandomLoc, FVector(200.f)))
			{
				AreaAttackTargetLocations.Add(NavRandomLoc.Location);
				bFound = true;
				UE_LOG(LogTemp, Warning, TEXT("MageBoss: Area Target %d (Random Near Player): %s"), i + 2, *NavRandomLoc.Location.ToString());
				break;
			}
		}
		if (!bFound)
		{
			AreaAttackTargetLocations.Add(RandomPoint);
			UE_LOG(LogTemp, Warning, TEXT("MageBoss: Area Target %d (Random Near Player - Fallback): %s"), i + 2, *RandomPoint.ToString());
		}
	}

	ActiveAreaAttackIndicators.Empty(); // Bersihkan referensi indikator lama

	// Spawn efek indikator di setiap lokasi target
	for (const FVector& TargetLoc : AreaAttackTargetLocations)
	{
		if (AreaAttackIndicatorEffect)
		{
			UNiagaraComponent* SpawnedIndicator = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				this,
				AreaAttackIndicatorEffect,
				TargetLoc + FVector(0.f, 0.f, -25.f), // Offset Z
				FRotator::ZeroRotator,
				FVector(1.0f),
				false, // Set ini ke FALSE untuk kontrol lifespan manual
				true,
				ENCPoolMethod::None,
				true
			);
			if (IsValid(SpawnedIndicator))
			{
				ActiveAreaAttackIndicators.Add(SpawnedIndicator);
				FTimerHandle IndicatorLifeSpanTimer;
				FTimerDelegate Delegate;
				Delegate.BindLambda([EffectComp = SpawnedIndicator]() // Capture by value
				{
					if (IsValid(EffectComp))
					{
						EffectComp->DestroyComponent();
					}
				});
				GetWorldTimerManager().SetTimer(IndicatorLifeSpanTimer, Delegate, AreaAttackIndicatorLifeSpan, false);
			}
		}
	}
	if (AreaAttackChannelSound) { UGameplayStatics::PlaySoundAtLocation(this, AreaAttackChannelSound, GetActorLocation()); }

	UE_LOG(LogTemp, Warning, TEXT("MageBoss: Starting Area Attack Channeling for %f seconds. Targeting %d areas."), AreaAttackChannelDuration, AreaAttackTargetLocations.Num());

	GetWorldTimerManager().SetTimer(
		AreaAttackChannelTimerHandle,
		this,
		&AMageBoss::ExecuteAreaAttackDamage,
		AreaAttackChannelDuration,
		false
	);

	bCanPerformAreaAttack = false;
	GetWorldTimerManager().SetTimer(
		AreaAttackCooldownTimerHandle,
		this,
		&AMageBoss::ResetAreaAttackCooldown,
		AreaAttackCooldown,
		false
	);
}

void AMageBoss::ExecuteAreaAttackDamage()
{
	UE_LOG(LogTemp, Warning, TEXT("MageBoss: Executing Area Attack Damage for %d targets!"), AreaAttackTargetLocations.Num());

	bIsChannelingAreaAttack = false;
	bIsAttacking = false;

	AActor* HitterActor = this;
	AController* HitterController = GetController();

	ActiveAreaAttackEffects.Empty(); // Bersihkan referensi efek impact lama

	for (const FVector& TargetLoc : AreaAttackTargetLocations)
	{
		// Spawn efek impact sebenarnya di setiap lokasi target
		if (AreaAttackEffect)
		{
			UNiagaraComponent* SpawnedEffect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				this,
				AreaAttackEffect,
				TargetLoc + FVector(0.f, 0.f, -25.f), // Offset Z untuk menempel tanah
				FRotator::ZeroRotator,
				FVector(1.0f),
				false, // Set ini ke FALSE untuk kontrol lifespan manual
				true,
				ENCPoolMethod::None,
				true
			);
			if (IsValid(SpawnedEffect))
			{
				ActiveAreaAttackEffects.Add(SpawnedEffect);
				FTimerHandle EffectLifeSpanTimer;
				FTimerDelegate Delegate;
				Delegate.BindLambda([EffectComp = SpawnedEffect]() // Capture by value
					{
						if (IsValid(EffectComp))
						{
							EffectComp->DestroyComponent();
						}
					});
				GetWorldTimerManager().SetTimer(EffectLifeSpanTimer, Delegate, AreaAttackEffectLifeSpan, false);
			}
		}
		if (AreaAttackSound) { UGameplayStatics::PlaySoundAtLocation(this, AreaAttackSound, TargetLoc); }

		TArray<AActor*> OverlappingActors;
		FCollisionShape SphereCollision = FCollisionShape::MakeSphere(AreaAttackRadius);

		TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
		ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECollisionChannel::ECC_Pawn));

		TArray<AActor*> ActorsToIgnore;
		ActorsToIgnore.Add(this);

		bool bHit = UKismetSystemLibrary::SphereOverlapActors(
			this,
			TargetLoc,
			AreaAttackRadius,
			ObjectTypes,
			ACharacter::StaticClass(),
			ActorsToIgnore,
			OverlappingActors
		);

		if (bHit)
		{
			for (AActor* Actor : OverlappingActors)
			{
				ASlashCharacter* PlayerChar = Cast<ASlashCharacter>(Actor);
				if (PlayerChar)
				{
					if (PlayerChar->OnSkillDamageApplied.IsBound())
					{
						PlayerChar->OnSkillDamageApplied.Broadcast(Actor, AreaAttackDamage);
						UE_LOG(LogTemp, Warning, TEXT("MageBoss: Applied %.0f Area Damage to %s via Event Dispatcher at %s."), AreaAttackDamage, *Actor->GetName(), *TargetLoc.ToString());
					}
					else
					{
						UGameplayStatics::ApplyDamage(
							Actor,
							AreaAttackDamage,
							HitterController,
							HitterActor,
							UDamageType::StaticClass()
						);
						UE_LOG(LogTemp, Warning, TEXT("MageBoss: Applied %.0f Area Damage to %s via UGameplayStatics (Fallback) at %s."), AreaAttackDamage, *Actor->GetName(), *TargetLoc.ToString());
					}

					IHitInterface* HitInterface = Cast<IHitInterface>(Actor);
					if (HitInterface)
					{
						HitInterface->Execute_GetHit(Actor, TargetLoc, HitterActor);
					}
				}
			}
		}
	}

	AreaAttackTargetLocations.Empty();

	AMageBossAIController* AIController = Cast<AMageBossAIController>(GetController());
	if (IsValid(AIController))
	{
		AIController->MakeDecision();
	}
}

void AMageBoss::HandleDamage(float DamageAmount)
{
	// ... Logika pengurangan darah ...
	Super::HandleDamage(DamageAmount); // Asumsi parent class ngurus HP

	if (Attributes && !Attributes->IsAlive())
	{
		// 1. Mainkan Animasi Death (Yang pendek itu)
		// UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		// if (AnimInstance && DeathMontage) ... (Kode lama Anda)

		// 2. Spawn Drop Item (Kode yang tadi kita buat)
		if (!bStoryCoreSpawned)
		{
			SpawnStoryCore();
			bStoryCoreSpawned = true;
		}

		// === 3. SET TIMER RAGDOLL ===
		// Triknya di sini: Jangan langsung Ragdoll.
		// Beri waktu misal 1.5 detik atau 0.5 detik (sesuaikan durasi animasi death Anda)
		// Biar dia akting sakit dulu, baru jatuh lemas.

		float RagdollDelay = 0.5f; // Ubah angka ini sesuai selera!
		GetWorldTimerManager().SetTimer(RagdollTimer, this, &AMageBoss::EnableRagdoll, RagdollDelay, false);

		// Pastikan controller berhenti mengendalikan boss
		AMageBossAIController* AIController = Cast<AMageBossAIController>(GetController());
		if (AIController)
		{
			AIController->BrainComponent->StopLogic("Dead");
		}

		ASlashCharacter* PlayerChar = Cast<ASlashCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
		if (PlayerChar)
		{
			// 1. Simpan Lokasi Kematian Boss
			PlayerChar->BossDeathLocation = GetActorLocation();

			// Lapor tag Boss (pastikan di BP_MageBoss sudah ada Tag "MageBoss")
			PlayerChar->AddDefeatedBoss(FName("Boss_Mage"));

			// Auto Save biar aman
			PlayerChar->SaveGame();
		}
	}
}

void AMageBoss::SpawnStoryCore()
{
	UWorld* World = GetWorld();
	if (World && StoryCoreClass)
	{
		// GANTI NAMA VARIABEL: Dari 'SpawnLocation' menjadi 'CoreSpawnLocation'
		FVector CoreSpawnLocation = GetActorLocation();
		CoreSpawnLocation.Z += -100.f; // Naik 50 unit dari tanah

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = this;

		// Spawn Itemnya pakai variabel baru tadi
		AEndGameItem* SpawningCore = World->SpawnActor<AEndGameItem>(
			StoryCoreClass,
			CoreSpawnLocation, // <--- Pakai CoreSpawnLocation
			GetActorRotation(),
			SpawnParams
		);

		if (SpawningCore)
		{
			UE_LOG(LogTemp, Warning, TEXT("MageBoss: Story Core Dropped!"));
		}
	}
}

void AMageBoss::EnableRagdoll()
{
	// 1. Matikan Capsule Component
	// Biar pemain bisa jalan melewati mayat boss tanpa nabrak tembok gaib
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 2. Setting Mesh ke Mode Ragdoll (Physics)
	if (GetMesh())
	{
		// Ubah collision profile jadi 'Ragdoll' (bawaan Unreal)
		GetMesh()->SetCollisionProfileName(FName("Ragdoll"));

		// Nyalakan simulasi physics
		GetMesh()->SetSimulatePhysics(true);

		// Matikan update animasi biar hemat performa (opsional, tapi bagus)
		// GetMesh()->bPauseAnims = true; 
	}

	// 3. Matikan Movement Component
	// Biar AI/Navmesh berhenti ngurusin boss ini
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		GetCharacterMovement()->SetComponentTickEnabled(false);
	}
}

void AMageBoss::ResetAreaAttackCooldown()
{
	bCanPerformAreaAttack = true;
	GetWorldTimerManager().ClearTimer(AreaAttackCooldownTimerHandle);
	UE_LOG(LogTemp, Warning, TEXT("MageBoss: Area Attack cooldown reset."))
}

void AMageBoss::Teleport()
{
	// Cek apakah ada titik tujuan
	if (TeleportSpots.Num() == 0) return;

	// === LOGIKA BARU: HINDARI TITIK SAAT INI ===

	// 1. Buat array sementara untuk menampung titik yang valid (bukan tempat berdiri sekarang)
	TArray<AActor*> ValidSpots;
	FVector CurrentLocation = GetActorLocation();

	for (AActor* Spot : TeleportSpots)
	{
		// Cek jarak: Jika titiknya jauh (> 200 unit) dari posisi boss sekarang, berarti valid
		// Jika dekat (< 200 unit), berarti itu tempat boss berdiri sekarang, jangan dimasukkan
		if (Spot && FVector::Dist(Spot->GetActorLocation(), CurrentLocation) > 200.f)
		{
			ValidSpots.Add(Spot);
		}
	}

	// Jika tidak ada titik lain (cuma ada 1 titik di level), terpaksa pakai list asli
	if (ValidSpots.Num() == 0)
	{
		ValidSpots = TeleportSpots;
	}

	// 2. Pilih acak dari titik yang VALID saja
	int32 RandomIndex = FMath::RandRange(0, ValidSpots.Num() - 1);
	AActor* Destination = ValidSpots[RandomIndex];
	if (!Destination) return;
	// ============================================

	// Hitung Posisi (Kode Lama)
	float CapsuleHalfHeight = 0.f;
	if (GetCapsuleComponent())
	{
		CapsuleHalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}

	FVector GroundLocation = Destination->GetActorLocation();
	FVector NewBodyLocation = GroundLocation;
	NewBodyLocation.Z += CapsuleHalfHeight + TeleportVerticalOffset;

	FVector NewFeetLocation = NewBodyLocation;
	NewFeetLocation.Z -= CapsuleHalfHeight;

	// Efek Menghilang (Kode Lama)
	if (TeleportEffect)
	{
		FVector OldFeetLocation = GetActorLocation();
		OldFeetLocation.Z -= CapsuleHalfHeight;

		UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this, TeleportEffect, OldFeetLocation, GetActorRotation(), FVector(1.f), false
		);
		if (IsValid(NiagaraComp))
		{
			FTimerHandle DestroyTimer;
			FTimerDelegate DestroyDelegate;
			DestroyDelegate.BindLambda([NiagaraComp]() { if (IsValid(NiagaraComp)) NiagaraComp->DestroyComponent(); });
			GetWorldTimerManager().SetTimer(DestroyTimer, DestroyDelegate, TeleportEffectLifeSpan, false);
		}
	}

	if (TeleportSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, TeleportSound, GetActorLocation());
	}

	// === PINDAH LOKASI ===
	SetActorLocation(NewBodyLocation);

	// Efek Muncul (Kode Lama)
	if (TeleportEffect)
	{
		UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this, TeleportEffect, NewFeetLocation, GetActorRotation(), FVector(1.f), false
		);
		if (IsValid(NiagaraComp))
		{
			FTimerHandle DestroyTimer;
			FTimerDelegate DestroyDelegate;
			DestroyDelegate.BindLambda([NiagaraComp]() { if (IsValid(NiagaraComp)) NiagaraComp->DestroyComponent(); });
			GetWorldTimerManager().SetTimer(DestroyTimer, DestroyDelegate, TeleportEffectLifeSpan, false);
		}
	}

	if (TeleportSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, TeleportSound, NewBodyLocation);
	}

	// Cooldown & Reset State
	bCanTeleport = false;
	GetWorldTimerManager().SetTimer(TeleportCooldownTimerHandle, this, &AMageBoss::ResetTeleportCooldown, TeleportCooldown, false);

	bIsAttacking = false;
	bIsChannelingAreaAttack = false;

	// === LOGIKA BARU: SET FOCUS KE PEMAIN ===
	AMageBossAIController* AIController = Cast<AMageBossAIController>(GetController());
	if (IsValid(AIController))
	{
		// Cari Pemain
		ACharacter* PlayerChar = UGameplayStatics::GetPlayerCharacter(this, 0);
		if (PlayerChar)
		{
			// Paksa Boss langsung melihat ke arah pemain
			AIController->SetFocus(PlayerChar);

			// Opsional: Paksa update rotasi boss saat itu juga agar instan menghadap pemain
			FVector Direction = (PlayerChar->GetActorLocation() - GetActorLocation()).GetSafeNormal();
			Direction.Z = 0.f; // Jangan nunduk/dongak, cuma putar badan
			FRotator NewRot = Direction.Rotation();
			SetActorRotation(NewRot);
		}

		// Suruh AI mikir lagi (langsung siap-siap nembak)
		AIController->MakeDecision();
	}
	// ========================================

	UE_LOG(LogTemp, Warning, TEXT("MageBoss: Teleported to NEW Spot: %s"), *Destination->GetName());
}