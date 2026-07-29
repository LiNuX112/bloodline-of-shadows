// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/BaseCharacter.h"
#include "Characters/CharacterTypes.h"
#include "Enemy.generated.h"

class UHealthBarComponent;
class UPawnSensingComponent;

UCLASS()
class SLASH_API AEnemy : public ABaseCharacter
{
	GENERATED_BODY()

public:
	AEnemy();

	bool IsDead();

	/** <AActor> */
	virtual void Tick(float DeltaTime) override;
	virtual void Attack() override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void Destroyed() override;
	/** </AActor> */

	// === [BARU] Ranged Attack Functions ===
	void RangedAttack();

	UFUNCTION(BlueprintCallable)
	void SpawnRangedProjectile(); // Dipanggil via AnimNotify Blueprint
	// ======================================

	// === [UPDATE] Pindah ke Public & Const agar aman untuk BT ===
	bool IsAttacking() const;

	// Getter untuk Spawn Location
	FORCEINLINE FVector GetMySpawnLocation() const { return SpawnLocation; }

	// Helper untuk memilih target (pastikan public agar bisa dipanggil Task)
	AActor* GetNextPatrolTarget();

	/** <IHitInterface> */
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter) override;
	/** </IHitInterface> */

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Info")
	FString EnemyDisplayName = TEXT("Unknown Enemy");

	// Saklar: Jika True, matikan logika FSM C++ agar Behavior Tree bisa bekerja
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings")
	bool bUseBehaviorTree = false;

	// === DEBUG TESTING: Centang ini di Editor untuk tampilkan radius sphere & jarak ke pemain ===
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Settings|Debug")
	bool bShowDebug = false;


	UPROPERTY(EditInstanceOnly, Category = "AI Navigation")
	AActor* PatrolTarget;

	// [FIX] Dipanggil oleh SpawnVolume setelah spawn selesai
	void SetupSpawnedPatrol(TArray<AActor*> Points);

protected:
	/** <AActor> */
	virtual void BeginPlay() override;
	/** </AActor> */

	/** <ABaseCharacter> */
	virtual void Die_Implementation() override;
	void SpawnSoul();
	virtual bool CanAttack() override;
	virtual void AttackEnd() override;
	virtual void HandleDamage(float DamageAmount) override;
	/** </ABaseCharacter> */

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Combat")
	EEnemyState EnemyState = EEnemyState::EES_Patrolling;

	// === [BARU] Properti Ranged Attack ===
	UPROPERTY(EditAnywhere, Category = "Combat|Ranged")
	TSubclassOf<class AActor> RangedProjectileClass;

	UPROPERTY(EditAnywhere, Category = "Combat|Ranged")
	UAnimMontage* RangedAttackMontage;

	UPROPERTY(EditAnywhere, Category = "Combat|Ranged")
	FName RangedAttackSocketName = FName("BowSocket");
	// =====================================
private:

	/** AI Behavior */
	void InitializeEnemy();
	void CheckPatrolTarget();
	void CheckCombatTarget();
	void PatrolTimerFinished();
	void HideHealthBar();
	void ShowHealthBar();
	void LoseInterest();
	void StartPatrolling();
	void ChaseTarget();
	bool IsOutsideCombatRadius();
	bool IsOutsideAttackRadius();
	bool IsInsideAttackRadius();
	bool IsChasing();
	//bool IsAttacking();
	bool IsEngaged();
	void ClearPatrolTimer();
	void StartAttackTimer();
	void ClearAttackTimer();
	bool InTargetRange(AActor* Target, double Radius);
	void MoveToTarget(AActor* Target);
	AActor* ChoosePatrolTarget();
	void SpawnDefaultWeapon();

	FVector SpawnLocation; // Variabel baru
	
	UFUNCTION()
	void PawnSeen(APawn* SeenPawn);

	UPROPERTY(VisibleAnywhere)
	UHealthBarComponent* HealthBarWidget;

	UPROPERTY(VisibleAnywhere)
	UPawnSensingComponent* PawnSensing;

	UPROPERTY(EditDefaultsOnly, Category = Combat)
	TSubclassOf<class AWeapon> WeaponClass;

	UPROPERTY(EditAnywhere, Category = Combat)
	double CombatRadius = 1000.f;

	UPROPERTY(EditAnywhere, Category = Combat)
	double AttackRadius = 150.f;

	UPROPERTY(EditAnywhere, Category = Combat)
	double AcceptanceRadius = 50.f;

	UPROPERTY()
	class AAIController* EnemyController;

	UPROPERTY(EditInstanceOnly, Category = "AI Navigation")
	TArray<AActor*> PatrolTargets;

	UPROPERTY(EditAnywhere)
	double PatrolRadius = 200.f;

	FTimerHandle PatrolTimer;

	UPROPERTY(EditAnywhere, Category = "AI Navigation")
	float PatrolWaitMin = 5.f;

	UPROPERTY(EditAnywhere, Category = "AI Navigation")
	float PatrolWaitMax = 10.f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float PatrollingSpeed = 125.f;

	FTimerHandle AttackTimer;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float AttckMin = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float AttackMax = 1.f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float ChasingSpeed = 300.f;

	UPROPERTY(EditAnywhere, Category = Combat)
	float DeathLifeSpan = 8.f;

	UPROPERTY(EditAnywhere, Category = Combat)
	TSubclassOf<class ASoul> SoulClass;
};
