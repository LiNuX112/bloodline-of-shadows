// Fill out your copyright notice in the Description page of Project Settings.


#include "NPC/SkillTrainerNPC.h"
#include "Dialog/DialogueComponent.h"
#include "Characters/SlashCharacter.h" // Untuk akses ke HUD dan AttributeComponent pemain
#include "HUD/SlashHUD.h" // Untuk akses ke SlashOverlay
#include "HUD/SlashOverlay.h" // Untuk akses ke SlashOverlay
#include "Kismet/GameplayStatics.h" // Untuk GetPlayerController
#include "GameFramework/CharacterMovementComponent.h"

ASkillTrainerNPC::ASkillTrainerNPC()
{
	// Set ini ke true jika NPC ini harus punya DialogueComponent
	bUseControllerRotationYaw = false; // Contoh setup Rotation
	GetCharacterMovement()->bOrientRotationToMovement = false; // Contoh setup Movement
	GetCharacterMovement()->MaxWalkSpeed = 0.f; // Contoh: NPC ini statis

	// Pastikan DialogueComponent dibuat di konstruktor ini jika tidak ada di BaseNPC
	DialogueComponent = CreateDefaultSubobject<UDialogueComponent>(TEXT("DialogueComponent"));
}

void ASkillTrainerNPC::BeginPlay()
{
	Super::BeginPlay();
}

void ASkillTrainerNPC::OpenSkillUpgradeUIForPlayer()
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (PlayerController)
	{
		ASlashCharacter* SlashChar = Cast<ASlashCharacter>(PlayerController->GetPawn());
		if (SlashChar)
		{
			// Panggil fungsi di SlashCharacter untuk membuka UI Skill
			// Kita akan tambahkan fungsi ini di SlashCharacter dan SlashOverlay
			SlashChar->OpenSkillUpgradeOverlay(); // Akan kita buat fungsi ini
			UE_LOG(LogTemp, Warning, TEXT("SkillTrainerNPC: Opening skill upgrade UI for player."));
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("SkillTrainerNPC: Player character is not ASlashCharacter."));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("SkillTrainerNPC: Player Controller not found."));
	}
}
