// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "BossTypes.h"
#include "MageBossAIController.generated.h"

class AMageBoss;
class ACharacter; // Untuk PlayerTarget
class UNavigationSystemV1;

/**
 * 
 */
UCLASS()
class SLASH_API AMageBossAIController : public AAIController
{
	GENERATED_BODY()
	
public:
	AMageBossAIController();

	FVector GetOptimalAttackLocation();

	FTimerHandle& GetDecisionTimerHandle() { return DecisionTimerHandle; }

	void SetAIState(EStateBos NewState);
	void MakeDecision();
	void ClearAIFocus();

	// <<<--- TAMBAHKAN INI UNTUK MENGONTROL TICK
	void SetAIControllerTickEnabled(bool bEnabled);
	// >>>-------------------------------------

	UFUNCTION()
	void OnBossTakesDamage(AActor* DamageCauser);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override; // Tick untuk logika AI sederhana

	virtual void OnPossess(APawn* InPawn) override;

	FTimerHandle DecisionTimerHandle;

	void SetAIFocusOnActor(AActor* TargetActor);
	void SetAIFocusOnLocation(FVector TargetLocation);
	
private:
	bool bJustRepositioned = false;
	bool bIsRetreating = false;

	UPROPERTY()
	AMageBoss* ControlledMageBoss;

	UPROPERTY()
	ACharacter* PlayerTarget;

	UPROPERTY(VisibleAnywhere, Category = "AI State")
	EStateBos CurrentAIState;

	UPROPERTY(EditAnywhere, Category = "AI")
	float ChaseSpeed = 600.f; // Kecepatan mengejar

	UPROPERTY(EditAnywhere, Category = "AI")
	float AttackRange = 1500.f; // Jarak serang

	// === PROPERTI BARU UNTUK JARAK OPTIMAL RANGED ATTACK ===
	UPROPERTY(EditAnywhere, Category = "AI|Mage")
	float OptimalRangedAttackDistance = 1000.f;

	UPROPERTY(EditAnywhere, Category = "AI|Melee")
	float MeleeAttackRange = 200.f;

	UPROPERTY(EditAnywhere, Category = "AI|Mage")
	float OptimalAttackRangeMin = 850.f;

	UPROPERTY(EditAnywhere, Category = "AI|Mage")
	float OptimalAttackRangeMax = 1150.f;

	// === Properti Baru untuk Wandering dan Jeda ===
	UPROPERTY(EditAnywhere, Category = "AI|Wandering")
	float WanderRadius = 700.f; // Radius untuk mencari titik wandering di sekitar pemain

	UPROPERTY(EditAnywhere, Category = "AI|Wandering")
	float WanderAcceptanceRadius = 100.f; // Jarak bos dianggap sampai ke titik wandering

	UPROPERTY(EditAnywhere, Category = "AI|Wandering")
	float PauseDurationAfterWander = 3.f; // Durasi jeda setelah mencapai titik wandering

	UPROPERTY(EditAnywhere, Category = "AI|Decision")
	float DecisionDelay = 0.5f; // Jeda singkat setelah setiap aksi untuk memutuskan selanjutnya

	UPROPERTY(EditAnywhere, Category = "AI|Movement") // New property for walking speed during wander
	float PatrollingSpeed = 200.f;

	bool bIsPausingAfterWander; // Status apakah bos sedang dalam jeda setelah wandering
	FTimerHandle PauseTimerHandle; // Timer untuk jeda

	bool bHasWanderTarget; // Apakah bos sedang dalam perjalanan menuju titik wandering
	FVector WanderTargetLocation; // Lokasi tujuan wandering saat ini

	// Fungsi untuk memulai jeda
	void StartWanderPause();
	// Fungsi yang dipanggil setelah jeda selesai
	void EndWanderPause();
	// ============================================

	 // Fungsi yang menggunakan int32
	 // Fungsi utama untuk pengambilan keputusan AI

	bool FindOptimalRangedAttackLocation(FVector& OutLocation);
	bool FindWanderLocationAroundPlayer(FVector& OutLocation);

	void FindPlayerTarget();
	void MoveToPlayer();
	void PerformAttackLogic(); // Memanggil PerformMageAttack di MageBoss
};
