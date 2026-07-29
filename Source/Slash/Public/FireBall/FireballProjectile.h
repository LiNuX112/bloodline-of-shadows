// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FireballProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UParticleSystem;
class UNiagaraSystem;
class USoundBase;

UCLASS()
class SLASH_API AFireballProjectile : public AActor
{
	GENERATED_BODY()
	
public:	

	AFireballProjectile();
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, Category = "Damage")
	float Damage;

	// Radius area ledakan — semua target dalam radius ini akan kena damage
	UPROPERTY(EditAnywhere, Category = "Damage")
	float ExplosionRadius = 200.f;

	// [FIX BOSS] Flag pembeda: apakah fireball ini milik enemy/boss?
	// - false (default) = milik Player → hanya actor bertag "Enemy" yang kena damage
	// - true            = milik Boss   → hanya Player (ASlashCharacter) yang kena damage
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	bool bIsEnemyProjectile = false;

protected:

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnSphereHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

private:	
	UPROPERTY(VisibleAnywhere)
	USphereComponent* Sphere;

	UPROPERTY(VisibleAnywhere)
	UProjectileMovementComponent* ProjectileMovement;

	UPROPERTY(EditAnywhere, Category = "Visuals")
	UParticleSystem* ProjectileEffect;

	UPROPERTY(EditAnywhere, Category = "Visuals")
	UNiagaraSystem* ProjectileNiagaraEffect;

	UPROPERTY(EditAnywhere, Category = "Visuals")
	UParticleSystem* HitEffect;

	UPROPERTY(EditAnywhere, Category = "Visuals")
	UNiagaraSystem* HitNiagaraEffect;

	UPROPERTY(EditAnywhere, Category = "Audio")
	USoundBase* HitSound;

	// Flag agar ledakan hanya terjadi sekali
	bool bExploded = false;

	// Fungsi inti: ledakan area di titik tertentu
	void ExplodeAtLocation(const FVector& ImpactPoint);

public:
	FORCEINLINE USphereComponent* GetSphere() const { return Sphere; }
	FORCEINLINE UProjectileMovementComponent* GetProjectileMovement() const { return ProjectileMovement; }
};
