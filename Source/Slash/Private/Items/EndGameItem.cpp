// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/EndGameItem.h"
#include "Characters/SlashCharacter.h"
#include "Components/WidgetComponent.h" // WAJIB ADA!
#include "Kismet/GameplayStatics.h"

void AEndGameItem::InteractWithItem()
{
    // 1. Panggil event Blueprint (Mulai cutscene/credit)
    EndGameSequence();

    ASlashCharacter* PlayerChar = Cast<ASlashCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (PlayerChar)
    {
        // Panggil fungsi yang baru kita buat
        PlayerChar->SetStoryItemCollected();
    }

    // 3. Matikan item ini biar tidak bisa diinteraksi lagi
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
}