// Fill out your copyright notice in the Description page of Project Settings.


#include "NPC/BaseNPC.h"
#include "Components/CapsuleComponent.h"

// Sets default values
ABaseNPC::ABaseNPC()
{
    PrimaryActorTick.bCanEverTick = false; // NPC biasanya tidak perlu Tick setiap frame jika statis

    // Konfigurasi default Mesh dan Capsule jika perlu
    GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
    GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -90.f)); // Sesuaikan posisi mesh ke dasar capsule
    GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f)); // Sesuaikan rotasi mesh (jika model menghadap Y)

    // Nonaktifkan AI Controller secara default jika NPC ini tidak akan bergerak/AI
    AIControllerClass = nullptr;
    AutoPossessAI = EAutoPossessAI::Disabled;
}

// Called when the game starts or when spawned
void ABaseNPC::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ABaseNPC::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void ABaseNPC::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

