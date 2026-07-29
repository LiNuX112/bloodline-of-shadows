// Fill out your copyright notice in the Description page of Project Settings.


#include "Bos/MageBossAIController.h"
#include "Bos/MageBoss.h" // Include MageBoss
#include "Kismet/GameplayStatics.h" // Untuk GetPlayerCharacter
#include "GameFramework/CharacterMovementComponent.h" // Untuk MaxWalkSpeed
#include "NavigationSystem.h" // Untuk navigasi (MoveTo)
#include "Navigation/PathFollowingComponent.h" // Ensure the correct path is included
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Characters/CharacterTypes.h"
#include "AIController.h"
#include "GameFramework/Actor.h"

AMageBossAIController::AMageBossAIController()
{
	bIsPausingAfterWander = false;
	bHasWanderTarget = false;
	CurrentAIState = EStateBos::MBAIS_Idle; // <<< Langsung ke Idle
	PrimaryActorTick.bCanEverTick = true;

}

FVector AMageBossAIController::GetOptimalAttackLocation()
{
	if (!PlayerTarget || !ControlledMageBoss) return FVector::ZeroVector;

	FVector ToPlayer = PlayerTarget->GetActorLocation() - ControlledMageBoss->GetActorLocation();
	ToPlayer = ToPlayer.GetSafeNormal();
	return PlayerTarget->GetActorLocation() - ToPlayer * OptimalRangedAttackDistance;
}

void AMageBossAIController::BeginPlay()
{
	Super::BeginPlay();

	
}

void AMageBossAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 1. Validasi
	if (!IsValid(ControlledMageBoss) || ControlledMageBoss->IsDead()) return;
	if (!IsValid(PlayerTarget)) PlayerTarget = UGameplayStatics::GetPlayerCharacter(this, 0);

	// 2. Sinkronisasi Target ke Pawn
	if (IsValid(PlayerTarget)) ControlledMageBoss->SetCombatTarget(PlayerTarget);

	// 3. Tentukan kapan harus "Mengunci Mata" ke Pemain
	// Kita ingin dia menatap pemain saat: Menyerang, Channeling, ATAU SEDANG REPOSISI (Mundur)
	bool bShouldFacePlayer = ControlledMageBoss->bIsAttacking ||
		ControlledMageBoss->bIsChannelingAreaAttack ||
		bIsPausingAfterWander ||
		CurrentAIState == EStateBos::MBAIS_Repositioning; // Tambahkan Repositioning di sini

	// 4. LOGIKA ROTASI MANUAL
	if (bShouldFacePlayer)
	{
		// Kalau sedang nyerang/mundur, stop movement normal (kecuali reposisi, biarkan kakinya jalan tapi badannya muter)
		if (!(CurrentAIState == EStateBos::MBAIS_Repositioning))
		{
			StopMovement();
		}

		if (IsValid(PlayerTarget))
		{
			// Hitung arah ke pemain
			FVector LookVector = PlayerTarget->GetActorLocation() - ControlledMageBoss->GetActorLocation();
			LookVector.Z = 0.f; // Abaikan tinggi
			FRotator TargetRot = FRotationMatrix::MakeFromX(LookVector).Rotator();

			// Putar badan secara paksa tapi halus
			FRotator SmoothRot = FMath::RInterpTo(ControlledMageBoss->GetActorRotation(), TargetRot, DeltaTime, 5.0f);
			ControlledMageBoss->SetActorRotation(SmoothRot);
		}

		// Jika sedang Attacking, jangan jalankan MakeDecision timer di bawah
		if (ControlledMageBoss->bIsAttacking || ControlledMageBoss->bIsChannelingAreaAttack) return;
	}

	// 5. TIMER KEPUTUSAN (Sama seperti sebelumnya)
	if (!GetWorldTimerManager().IsTimerActive(DecisionTimerHandle))
	{
		bool bShouldMakeImmediateDecision = (GetMoveStatus() == EPathFollowingStatus::Idle);
		GetWorldTimerManager().SetTimer(
			DecisionTimerHandle,
			this,
			&AMageBossAIController::MakeDecision,
			bShouldMakeImmediateDecision ? 0.1f : DecisionDelay,
			false
		);
	}
}

void AMageBossAIController::OnPossess(APawn* InPawn)
{
	ControlledMageBoss = Cast<AMageBoss>(InPawn);

	if (IsValid(ControlledMageBoss))
	{
		UE_LOG(LogTemp, Warning, TEXT("MageBossAIController: SUKSES Possess %s"), *ControlledMageBoss->GetName());

		// Setup Player Target
		PlayerTarget = UGameplayStatics::GetPlayerCharacter(this, 0);

		// Mulai Logika AI
		SetAIState(EStateBos::MBAIS_Idle);
		MakeDecision();
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("MageBossAIController: Failed to cast InPawn to MageBoss!"));
	}
}

void AMageBossAIController::OnBossTakesDamage(AActor* DamageCauser)
{
	// 1. Pastikan penyerang valid
	if (DamageCauser)
	{
		// Update target fokus AI ke penyerang (Player)
		SetAIFocusOnActor(DamageCauser);

		// Simpan referensi target jika belum punya
		// (Asumsi Anda punya variabel PlayerTarget atau sejenisnya, jika tidak, SetFocus sudah cukup)

		// 2. Jika Boss sedang bengong (Idle/Wandering), paksa dia bereaksi!
		if (CurrentAIState == EStateBos::MBAIS_Idle || CurrentAIState == EStateBos::MBAIS_Wandering)
		{
			// Paksa buat keputusan baru (misal: langsung serang atau teleport)
			MakeDecision();
		}
	}
}

void AMageBossAIController::StartWanderPause()
{
	SetAIState(EStateBos::MBAIS_Pausing);
	SetAIFocusOnActor(PlayerTarget); // Focus on player during pause
	GetWorldTimerManager().SetTimer(
		PauseTimerHandle,
		this,
		&AMageBossAIController::EndWanderPause,
		PauseDurationAfterWander,
		false
	);
	UE_LOG(LogTemp, Warning, TEXT("Mage Boss AI: Starting %f second pause after wandering."), PauseDurationAfterWander);
}

void AMageBossAIController::EndWanderPause()
{
	GetWorldTimerManager().ClearTimer(PauseTimerHandle);
	UE_LOG(LogTemp, Warning, TEXT("Mage Boss AI: Pause after wandering ended."));
	// Jika menggunakan EStateBos:
	SetAIState(EStateBos::MBAIS_Idle);
	// Jika masih menggunakan uint8:
	// SetAIState(MBAIS_Idle);
	MakeDecision();
}

void AMageBossAIController::SetAIState(EStateBos NewState)
{
	if (CurrentAIState == NewState) return;

	CurrentAIState = NewState;
	StopMovement(); // Pastikan boss stops movement immediately when state changes
	ClearAIFocus(); // Clear focus (new focus will be set by the new state's logic)
	bHasWanderTarget = false; // Reset wander target on state change
	GetWorldTimerManager().ClearTimer(DecisionTimerHandle); // Clear any pending decision timer

	// Set Movement Speed based on new state
	if (ControlledMageBoss && ControlledMageBoss->GetCharacterMovement())
	{
		if (NewState == EStateBos::MBAIS_Chasing || NewState == EStateBos::MBAIS_Repositioning)
		{
			// HAPUS: ... = ChaseSpeed;
			// GANTI JADI ANGKA LANGSUNG:
			ControlledMageBoss->GetCharacterMovement()->MaxWalkSpeed = 600.f;
		}
		else if (NewState == EStateBos::MBAIS_Wandering)
		{
			// HAPUS: ... = PatrollingSpeed;
			// GANTI JADI ANGKA LANGSUNG:
			ControlledMageBoss->GetCharacterMovement()->MaxWalkSpeed = 300.f;
		}
		else
		{
			ControlledMageBoss->GetCharacterMovement()->MaxWalkSpeed = 0.f;
		}
	}

	// Logging the state change
	FString DebugStateName = StaticEnum<EStateBos>()->GetNameStringByValue((int64)NewState);
	UE_LOG(LogTemp, Warning, TEXT("Mage Boss AI State: %s (%d)"), *DebugStateName, (int32)NewState);
}

// MageBossAIController.cpp

void AMageBossAIController::MakeDecision()
{
	// 1. SAFETY GUARD: Jangan ganggu kalau sedang sibuk
	if (IsValid(ControlledMageBoss))
	{
		if (ControlledMageBoss->bIsAttacking || ControlledMageBoss->bIsChannelingAreaAttack || bIsPausingAfterWander)
		{
			return;
		}
	}

	PlayerTarget = UGameplayStatics::GetPlayerCharacter(this, 0);
	// Validasi Safety Check
	if (!IsValid(ControlledMageBoss) || ControlledMageBoss->IsDead() || !IsValid(PlayerTarget) || !Cast<ABaseCharacter>(PlayerTarget)->IsAlive())
	{
		SetAIState(EStateBos::MBAIS_Idle);
		StopMovement();
		ClearAIFocus();
		GetWorldTimerManager().ClearTimer(DecisionTimerHandle);
		return;
	}

	float DistanceToPlayer = FVector::Dist(ControlledMageBoss->GetActorLocation(), PlayerTarget->GetActorLocation());
	bool bCanSeePlayer = DistanceToPlayer < 5000.f;

	bool bCanAttackNow = ControlledMageBoss->bCanPerformMageAttack;
	bool bCanAreaAttackNow = ControlledMageBoss->bCanPerformAreaAttack;

	bool bInOptimalRangedAttackRange = (DistanceToPlayer >= OptimalAttackRangeMin && DistanceToPlayer <= OptimalAttackRangeMax);
	bool bInAreaAttackRange = (DistanceToPlayer <= ControlledMageBoss->AreaAttackRadius + WanderAcceptanceRadius);

	// --- PRIORITY 1: TERLALU DEKAT? MUNDUR! ---
	// Pindahkan logika mundur darurat ke sini agar lebih responsif
	if (DistanceToPlayer < MeleeAttackRange)
	{
		FVector RetreatLocation;
		// Gunakan fungsi mundur yang sudah ada
		if (FindOptimalRangedAttackLocation(RetreatLocation))
		{
			SetAIState(EStateBos::MBAIS_Repositioning);
			MoveToLocation(RetreatLocation, WanderAcceptanceRadius, false, true, false, false, nullptr, true);
			UE_LOG(LogTemp, Warning, TEXT("Mage Boss AI: DECISION - TOO CLOSE (%.0f < %.0f), RETREATING."), DistanceToPlayer, MeleeAttackRange);
			// Kasih waktu 1 detik buat mundur
			GetWorldTimerManager().SetTimer(DecisionTimerHandle, this, &AMageBossAIController::MakeDecision, 1.0f, false);
			return;
		}
	}

	// --- PRIORITY 2 & 3: SERANGAN (Area & Ranged) ---
	// (Kode sama seperti sebelumnya, tidak perlu diubah)
	if (bInAreaAttackRange && bCanAreaAttackNow && bCanSeePlayer)
	{
		if (GetMoveStatus() == EPathFollowingStatus::Idle || !bHasWanderTarget)
		{
			SetAIState(EStateBos::MBAIS_ChannelingAreaAttack);
			ControlledMageBoss->PerformAreaAttackSkill();
			return;
		}
	}
	else if (bCanAttackNow && bInOptimalRangedAttackRange && bCanSeePlayer)
	{
		if (GetMoveStatus() == EPathFollowingStatus::Idle || !bHasWanderTarget)
		{
			SetAIState(EStateBos::MBAIS_Attacking);
			ControlledMageBoss->PerformMageAttack();
			return;
		}
	}

	// --- PRIORITY 4: Movement Logic (PERBAIKAN UTAMA DI SINI) ---

	// Cek apakah masih bergerak?
	if (GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		return; // Biarkan dia jalan sampai tujuan
	}

	// Sub-priority 5.1: MAJU jika jarak lebih jauh dari Optimal Max (1150)
	// SEBELUMNYA: DistanceToPlayer > AttackRange (1500) <-- INI YANG BIKIN STUCK
	if (DistanceToPlayer > OptimalAttackRangeMax)
	{
		SetAIState(EStateBos::MBAIS_Chasing);
		MoveToPlayer(); // MoveToPlayer tujuannya ke jarak 1000 (Optimal)

		// Beri waktu 1.0 detik untuk lari mendekat
		GetWorldTimerManager().SetTimer(
			DecisionTimerHandle,
			this,
			&AMageBossAIController::MakeDecision,
			1.0f,
			false
		);

		UE_LOG(LogTemp, Warning, TEXT("Mage Boss AI: DECISION - DISTANCE %.0f > %.0f. APPROACHING PLAYER."), DistanceToPlayer, OptimalAttackRangeMax);
		return;
	}

	// Sub-priority 5.2: MUNDUR hanya jika jarak KURANG DARI Optimal Min (850)
	// SEBELUMNYA: !bInOptimalRangedAttackRange (yang artinya bisa < 850 atau > 1150)
	else if (DistanceToPlayer < OptimalAttackRangeMin)
	{
		FVector RepositionLocation;
		// Fungsi ini menghitung titik mundur (Retreat)
		if (FindOptimalRangedAttackLocation(RepositionLocation))
		{
			SetAIState(EStateBos::MBAIS_Repositioning);
			MoveToLocation(RepositionLocation, WanderAcceptanceRadius, false, true, false, false, nullptr, true);
			bHasWanderTarget = false;

			UE_LOG(LogTemp, Warning, TEXT("Mage Boss AI: DECISION - TOO CLOSE (%.0f < %.0f). REPOSITIONING BACK."), DistanceToPlayer, OptimalAttackRangeMin);

			// Beri waktu 1.5 detik untuk mundur
			GetWorldTimerManager().SetTimer(
				DecisionTimerHandle,
				this,
				&AMageBossAIController::MakeDecision,
				1.5f,
				false
			);
			return;
		}
	}

	// PRIORITY 6: Wandering (Jika sudah di "Sweet Spot" 850-1150 tapi skill cooldown)
	// ... (Sisa kode wandering biarkan sama)
	if (!bCanAttackNow && !bCanAreaAttackNow)
	{
		FVector WanderLocation;
		if (FindWanderLocationAroundPlayer(WanderLocation))
		{
			SetAIState(EStateBos::MBAIS_Wandering);
			WanderTargetLocation = WanderLocation;
			bHasWanderTarget = true;
			SetAIFocusOnLocation(WanderTargetLocation);
			MoveToLocation(WanderTargetLocation, WanderAcceptanceRadius, false, true, false, false, nullptr, true);

			GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &AMageBossAIController::MakeDecision));
			return;
		}
	}

	// Fallback Idle
	SetAIState(EStateBos::MBAIS_Idle);
	GetWorldTimerManager().SetTimer(DecisionTimerHandle, this, &AMageBossAIController::MakeDecision, DecisionDelay, false);
}

bool AMageBossAIController::FindOptimalRangedAttackLocation(FVector& OutLocation)
{
	if (!PlayerTarget || !ControlledMageBoss)
	{
		return false;
	}

	const FVector BossLocation = ControlledMageBoss->GetActorLocation();
	const FVector PlayerLocation = PlayerTarget->GetActorLocation();

	// Cari posisi menjauh
	const FVector RetreatDirection = (BossLocation - PlayerLocation).GetSafeNormal();
	const float RetreatDistance = 800.f; // Lebih jauh untuk keamanan
	const FVector DesiredLocation = BossLocation + RetreatDirection * RetreatDistance;

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation NavLocation;

	// Proyeksi ke NavMesh dengan extent lebih besar
	if (NavSys && NavSys->ProjectPointToNavigation(DesiredLocation, NavLocation, FVector(300.f)))
	{
		OutLocation = NavLocation.Location;
		UE_LOG(LogTemp, Warning, TEXT("Mage Boss AI: Found retreat location: %s"), *OutLocation.ToString());
		return true;
	}

	// === Fallback: random area ===
	UE_LOG(LogTemp, Warning, TEXT("Mage Boss AI: Retreat failed. Trying fallback random location..."));

	if (NavSys && NavSys->GetRandomReachablePointInRadius(BossLocation, 1200.f, NavLocation))
	{
		OutLocation = NavLocation.Location;
		UE_LOG(LogTemp, Warning, TEXT("Mage Boss AI: Fallback random location: %s"), *OutLocation.ToString());
		return true;
	}

	UE_LOG(LogTemp, Warning, TEXT("Mage Boss AI: Retreat AND fallback both failed."));
	return false;
}

bool AMageBossAIController::FindWanderLocationAroundPlayer(FVector& OutLocation)
{
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSys || !IsValid(PlayerTarget) || !IsValid(ControlledMageBoss)) return false;

	FNavLocation ResultLocation;
	// Cari titik dalam WanderRadius dari PlayerTarget
	if (NavSys->GetRandomPointInNavigableRadius(PlayerTarget->GetActorLocation(), WanderRadius, ResultLocation))
	{
		// Filter: Pastikan titik tidak terlalu dekat ke pemain (di luar MeleeAttackRange)
		// dan tidak terlalu jauh (di dalam AttackRange)
		float DistToPlayerFromFoundPoint = FVector::Dist(ResultLocation.Location, PlayerTarget->GetActorLocation());
		if (DistToPlayerFromFoundPoint > MeleeAttackRange && // Tidak menempel
			DistToPlayerFromFoundPoint <= AttackRange) // Masih dalam jangkauan
		{
			OutLocation = ResultLocation.Location;
			return true;
		}
	}
	return false;
}

void AMageBossAIController::FindPlayerTarget()
{
	PlayerTarget = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!IsValid(PlayerTarget))
	{
		UE_LOG(LogTemp, Warning, TEXT("MageBossAIController: Player character not found in FindPlayerTarget."));
	}
}

void AMageBossAIController::MoveToPlayer()
{
	if (!IsValid(PlayerTarget) || !IsValid(ControlledMageBoss)) return;

	FAIMoveRequest MoveRequest;
	MoveRequest.SetGoalLocation(GetOptimalAttackLocation());
	MoveRequest.SetAcceptanceRadius(WanderAcceptanceRadius);

	MoveTo(MoveRequest);
}

void AMageBossAIController::PerformAttackLogic()
{
	if (!IsValid(ControlledMageBoss) || !IsValid(PlayerTarget)) return;

	ControlledMageBoss->PerformMageAttack();
	// Penting: Setelah PerformMageAttack(), AI tidak boleh langsung membuat keputusan baru.
	// Keputusan baru akan dipicu oleh Montage Notify di AMageBoss.
}

void AMageBossAIController::SetAIFocusOnActor(AActor* TargetActor)
{
	if (IsValid(TargetActor))
	{
		SetFocus(TargetActor, EAIFocusPriority::Gameplay);
	}
	else {
		ClearFocus(EAIFocusPriority::Gameplay);
	}
}

void AMageBossAIController::SetAIFocusOnLocation(FVector TargetLocation)
{
	// Workaround untuk compiler yang tidak menemukan SetFocus(FVector)
	FActorSpawnParameters SpawnParams;
	SpawnParams.bNoFail = true;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AActor* DummyFocusActor = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), TargetLocation, FRotator::ZeroRotator, SpawnParams);

	if (IsValid(DummyFocusActor))
	{
		DummyFocusActor->SetActorHiddenInGame(true);
		DummyFocusActor->SetActorEnableCollision(false);
		DummyFocusActor->SetLifeSpan(0.1f);

		SetFocus(DummyFocusActor, EAIFocusPriority::Gameplay);
	}
	else {
		ClearFocus(EAIFocusPriority::Gameplay);
	}
}

void AMageBossAIController::ClearAIFocus()
{
	ClearFocus(EAIFocusPriority::Gameplay);
}

void AMageBossAIController::SetAIControllerTickEnabled(bool bEnabled)
{
	SetActorTickEnabled(bEnabled);
	UE_LOG(LogTemp, Warning, TEXT("MageBossAIController: Tick Enabled: %s"), bEnabled ? TEXT("True") : TEXT("False"));
}
