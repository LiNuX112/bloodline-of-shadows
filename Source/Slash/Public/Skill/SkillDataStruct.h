#pragma once

#include "CoreMinimal.h"
#include "SkillType.h"
#include "SkillDataStruct.generated.h"

USTRUCT(BlueprintType)
struct FSkillData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<float> DamageLevels;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<float> CooldownLevels;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<float> HealPercentLevels; // hanya untuk Heal

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<float> DurationLevels; // untuk Stop Trap

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 UnlockCost = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Description;

	float GetDamage() const
	{
		return Level > 0 ? DamageLevels[FMath::Clamp(Level - 1, 0, DamageLevels.Num() - 1)] : 0.f;
	}

	float GetCooldown() const
	{
		return Level > 0 ? CooldownLevels[FMath::Clamp(Level - 1, 0, CooldownLevels.Num() - 1)] : 0.f;
	}

	float GetHealPercent() const
	{
		return Level > 0 && HealPercentLevels.Num() > 0 ? HealPercentLevels[FMath::Clamp(Level - 1, 0, HealPercentLevels.Num() - 1)] : 0.f;
	}

	// --- FUNGSI BARU UNTUK STOP TRAP ---
	float GetDuration() const
	{
		return Level > 0 && DurationLevels.Num() > 0 ? DurationLevels[FMath::Clamp(Level - 1, 0, DurationLevels.Num() - 1)] : 0.f;
	}
	// -----------------------------------

	int32 GetUpgradeCost() const
	{
		return 1; // Tetap 1 untuk semua level
	}
};