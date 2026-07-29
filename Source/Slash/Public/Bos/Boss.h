// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enemy/Enemy.h"
#include "Boss.generated.h"

/**
 * 
 */
UCLASS()
class SLASH_API ABoss : public AEnemy
{
	GENERATED_BODY()
	
protected:
    virtual void BeginPlay() override;

public:
    // Fungsi bawaan Enemy untuk kena hit (kita override)
    virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter) override;

private:
    // Array untuk menyimpan daftar Target Point yang kita taruh di editor tadi
    UPROPERTY()
    TArray<AActor*> TeleportSpots;

    // Fungsi Logika Teleport
    void Teleport();

    // Timer agar Boss tidak teleport terus-menerus (spam)
    FTimerHandle TeleportTimer;
    bool bCanTeleport = true;
    void ResetTeleportCooldown();

    // Settingan Cooldown (bisa diatur di BP)
    UPROPERTY(EditAnywhere, Category = "Combat")
    float TeleportCooldown = 5.0f;

    // Efek Visual (Opsional)
    UPROPERTY(EditAnywhere, Category = "Combat")
    class UNiagaraSystem* TeleportEffect;
};
