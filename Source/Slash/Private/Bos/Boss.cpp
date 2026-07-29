// Fill out your copyright notice in the Description page of Project Settings.


#include "Bos/Boss.h"
#include "Kismet/GameplayStatics.h" // Wajib untuk GetAllActorsWithTag
#include "NiagaraFunctionLibrary.h" // Wajib untuk SpawnSystemAtLocation

void ABoss::BeginPlay()
{
    Super::BeginPlay();

    // 1. CARI SEMUA TITIK DI LEVEL SAAT GAME MULAI
    // Fungsi ini akan mencari semua actor yang punya tag "BossTeleportSpot"
    UGameplayStatics::GetAllActorsWithTag(this, FName("BossTeleportSpot"), TeleportSpots);

    // Debugging: Pastikan ketemu
    if (TeleportSpots.Num() > 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Boss found %d teleport spots!"), TeleportSpots.Num());
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Boss found NO teleport spots! Did you forget to add Tags in Editor?"));
    }
}

void ABoss::GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter)
{
    Super::GetHit_Implementation(ImpactPoint, Hitter);

    // Jika Boss masih hidup DAN Cooldown aman -> TELEPORT!
    if (IsAlive() && bCanTeleport)
    {
        Teleport();
    }
}

void ABoss::Teleport()
{
    // Validasi: Kalau tidak ada titik tujuan, batalkan
    if (TeleportSpots.Num() == 0) return;

    // 1. Pilih lokasi acak dari array
    int32 RandomIndex = FMath::RandRange(0, TeleportSpots.Num() - 1);
    AActor* Destination = TeleportSpots[RandomIndex];

    // 2. Mainkan Efek Menghilang (di lokasi lama)
    if (TeleportEffect)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, TeleportEffect, GetActorLocation());
    }

    // 3. PINDAHKAN BOSS (Teleportasi instan)
    SetActorLocation(Destination->GetActorLocation());

    // 4. Mainkan Efek Muncul (di lokasi baru)
    if (TeleportEffect)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, TeleportEffect, GetActorLocation());
    }

    // 5. Mulai Cooldown (Biar gak bisa langsung teleport lagi)
    bCanTeleport = false;
    GetWorldTimerManager().SetTimer(TeleportTimer, this, &ABoss::ResetTeleportCooldown, TeleportCooldown, false);
}

void ABoss::ResetTeleportCooldown()
{
    bCanTeleport = true;
}