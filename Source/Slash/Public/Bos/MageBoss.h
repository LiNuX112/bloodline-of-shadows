// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enemy/Enemy.h"
#include "NiagaraComponent.h"
#include "MageBoss.generated.h"

class AMageBossAIController; // Forward declaration for AI Controller
class AFireballProjectile;
class UAnimMontage;
class UAttributeComponent;
class USoundBase; // For teleport sound
class UBoxComponent;
class AEndGameItem;

/**
 * 
 */
UCLASS()
class SLASH_API AMageBoss : public AEnemy
{
	GENERATED_BODY()
public:
	AMageBoss();
	virtual void Tick(float DeltaTime) override;

	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter) override;

	FTimerHandle PlayerOutOfNavMeshTimerHandle;
	
	void StartPlayerOutOfNavMeshTimer();
	void ResetPlayerOutOfNavMeshTimer();
	void HandlePlayerOutOfNavMesh(); // Fungsi yang dipanggil saat timer selesai

	// Fungsi untuk mereset boss
	void ResetBossEncounter();

	// === PERBAIKAN KRUSIAL: Tambahkan UPROPERTY() untuk status boolean ===
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Boss|State")
	bool bCanPerformMageAttack = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Boss|State")
	bool bIsAttacking = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Boss|State")
	bool bCanTeleport = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Boss|State")
	bool bCanPerformAreaAttack = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Boss|State")
	bool bIsChannelingAreaAttack = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Area Attack Skill")
	float AreaAttackRadius = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Area Attack Skill")
	float AreaAttackIndicatorLifeSpan = 2.0f; // Durasi efek indikator sebelum damage

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Area Attack Skill")
	float AreaAttackEffectLifeSpan = 2.0f; // Durasi efek setelah damage

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Teleport Skill")
	float TeleportEffectLifeSpan = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Boss|Reset")
	float PlayerOutOfNavMeshDuration = 5.0f; // Durasi pemain di luar NavMesh sebelum reset
	// =====================================================================

	// === PERBAIKAN KRUSIAL: Tambahkan UFUNCTION() untuk fungsi reset cooldown ===
	UFUNCTION()
	void ResetMageAttackCooldown();

	UFUNCTION()
	void ResetTeleportCooldown();

	UFUNCTION()
	void ResetAreaAttackCooldown();

	UFUNCTION()
	void ExecuteAreaAttackDamage(); // Fungsi untuk eksekusi damage setelah channeling
	// ==============================================================================

	UFUNCTION(BlueprintCallable, Category = "Attack")
	bool IsAttackReady() const;

	UFUNCTION(BlueprintCallable, Category = "Boss|Mage Skill")
	void PerformMageAttack();

	UFUNCTION(BlueprintCallable)
	void OnMageAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UFUNCTION(BlueprintCallable)
	bool CanPerformMageAttack() const { return bCanPerformMageAttack; }

	UFUNCTION(BlueprintCallable, Category = "Boss|Area Attack Skill")
	void PerformAreaAttackSkill();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Mage Skill")
	float MageAttackRange = 1500.f; // Max range untuk Mage Attack
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void HandleDamage(float DamageAmount) override;

	// Timer untuk delay sebelum ragdoll aktif
	FTimerHandle RagdollTimer;

	// Variabel penjaga agar item tidak spawn 2 kali kalau dipukul pas mati
	bool bStoryCoreSpawned = false;

	// Fungsi Spawn
	void SpawnStoryCore();

	// Fungsi untuk bikin boss lemas (physics physics)
	void EnableRagdoll();

	// === Properti Skill Mage (Fireball) ===
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Mage Skill")
	TSubclassOf<AFireballProjectile> BossProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Mage Skill")
	FName ProjectileSpawnSocket = FName("hand_r");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Mage Skill")
	float MageAttackDamage = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Mage Skill")
	float MageAttackCooldown = 3.f;

	// === Properti & Fungsi Teleport Skill ===
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Teleport Skill")
	UNiagaraSystem* TeleportEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Teleport Skill")
	USoundBase* TeleportSound;

	UPROPERTY()
	TArray<UNiagaraComponent*> ActiveAreaAttackIndicators; // Untuk indikator multi-area

	UPROPERTY()
	TArray<UNiagaraComponent*> ActiveAreaAttackEffects; // Untuk efek impact multi-area

	UPROPERTY()
	UNiagaraComponent* ActiveTeleportEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Teleport Skill")
	float TeleportCooldown = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Teleport Skill")
	float TeleportVerticalOffset = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Teleport Skill")
	float TeleportDistance = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Teleport Skill")
	float TeleportMaxRange = 1500.f;

	// === Properti & Fungsi Area Attack Skill ===
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Area Attack Skill")
	UNiagaraSystem* AreaAttackIndicatorEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Area Attack Skill")
	USoundBase* AreaAttackChannelSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Area Attack Skill")
	UNiagaraSystem* AreaAttackEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Area Attack Skill")
	USoundBase* AreaAttackSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Area Attack Skill")
	float AreaAttackDamage = 75.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Area Attack Skill")
	float AreaAttackCooldown = 7.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Area Attack Skill")
	float AreaAttackChannelDuration = 3.f;

	UPROPERTY()
	TArray<FVector> AreaAttackTargetLocations;

	// === PERBAIKAN KRUSIAL: Tambahkan UPROPERTY() untuk FTimerHandle ===
	UPROPERTY()
	FTimerHandle MageAttackCooldownTimerHandle;
	UPROPERTY()
	FTimerHandle TeleportCooldownTimerHandle;
	UPROPERTY()
	FTimerHandle AreaAttackCooldownTimerHandle;
	UPROPERTY()
	FTimerHandle AreaAttackChannelTimerHandle;

	UPROPERTY(EditAnywhere, Category = "Boss|Loot")
	TSubclassOf<AEndGameItem> StoryCoreClass;
	
private:
	UPROPERTY()
	TArray<AActor*> TeleportSpots;

	// Fungsi utama teleport
	void Teleport();
};
