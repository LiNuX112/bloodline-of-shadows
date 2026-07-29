// Fill out your copyright notice in the Description page of Project Settings.


#include "Bos/BossCharacter.h"
#include "Bos/BossAIController.h" // Tambahkan include ini
#include "GameFramework/CharacterMovementComponent.h"

ABossCharacter::ABossCharacter()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// === TAMBAHKAN INI ===
	// Set AIControllerClass default ke ABossAIController
	AIControllerClass = ABossAIController::StaticClass();
	// Mengaktifkan AI untuk dikendalikan oleh controller
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	// =====================

	// Anda mungkin ingin menyesuaikan properti default dari AEnemy atau ABaseCharacter di sini
	// Misalnya, HP awal yang lebih tinggi, kecepatan, dll.
	// Attributes->MaxHealth = 1000.f; 
	// Attributes->Health = 1000.f;
	// GetCharacterMovement()->MaxWalkSpeed = 400.f;
}

// Called when the game starts or when spawned
void ABossCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (GetController() == nullptr && BossAIControllerClass)
	{
		SpawnDefaultController();
	}

}

// Called every frame
void ABossCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}