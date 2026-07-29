// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Skill/SkillType.h"       // <<< Agar kenal ESkillType
#include "Quest/QuestTypes.h"      // <<< Agar kenal FQuestData
#include "Items/Weapons/Weapon.h"
#include "SlashSaveGame.generated.h"

/**
 * 
 */
UCLASS()
class SLASH_API USlashSaveGame : public USaveGame
{
	GENERATED_BODY()
	
public:
	USlashSaveGame();

	UPROPERTY(VisibleAnywhere, Category = Basic)
	FString SaveSlotName;

	UPROPERTY(VisibleAnywhere, Category = Basic)
	uint32 UserIndex;

	// === 1. LOCATIONS ===
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Location")
	FVector InitialSpawnLocation;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Location")
	FVector LastCheckpointLocation;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Location")
	bool bHasCheckpoint;

	// === 2. PLAYER STATS & CURRENCY ===
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Stats")
	float PlayerHealth;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Stats")
	float PlayerMaxHealth;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Stats")
	float PlayerStamina;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Stats")
	int32 PlayerLevel;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Stats")
	int32 XP; // Atau Souls untuk level up

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Currency")
	int32 Gold;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Currency")
	int32 Souls;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Stats")
	float PlayerMaxStamina;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Stats")
	float PlayerStaminaRegen;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Stats")
	int32 RequiredGoldToLevelUp;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Stats")
	int32 RequiredSoulsToLevelUp;

	// Simpan Class Senjata yang sedang dipakai (agar bisa spawn ulang saat load)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Inventory")
	TSubclassOf<AWeapon> CurrentWeaponClass;

	// Daftar nama unik (Tag) dari item (Senjata/Soul/Gold) yang sudah diambil
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Inventory")
	TArray<FName> CollectedItemTags;

	// === 3. SKILLS ===
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Skills")
	int32 SkillPoints;

	// Kita hanya perlu menyimpan LEVEL dari setiap skill.
	// Key: ESkillType, Value: Level (int32). 0 = Locked.
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Skills")
	TMap<ESkillType, int32> SavedSkillLevels;

	// === 4. QUESTS ===
	// Quest yang sedang berjalan (kita simpan seluruh struct karena di dalamnya ada progress objektif)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Quests")
	TArray<FQuestData> ActiveQuests;

	// ID Quest yang sudah selesai (agar tidak bisa diambil ulang)
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Quests")
	TArray<FName> CompletedQuestIDs;

	// === 5. WORLD STATE ===
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|World")
	TArray<FName> DefeatedBosses;

	UPROPERTY(VisibleAnywhere, Category = "SaveData|World")
	TArray<FName> TriggeredAreaIDs;

	UPROPERTY(VisibleAnywhere, Category = "SaveData|World")
	FVector MageBossDeathLocation;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Inventory")
	int32 CurrentWeaponLevel = 0;

	// === VOICE SETTINGS ===
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Voice")
	float SavedMicSensitivity = 1.0f; // Default 1.0

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "SaveData|Voice")
	int32 SavedMicIndex = 0; // Default 0
};
