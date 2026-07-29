// Fill out your copyright notice in the Description page of Project Settings.


#include "SlashSaveGame.h"

USlashSaveGame::USlashSaveGame()
{
	SaveSlotName = TEXT("DefaultSaveSlot");
	UserIndex = 0;
	bHasCheckpoint = false;
	InitialSpawnLocation = FVector::ZeroVector;
}