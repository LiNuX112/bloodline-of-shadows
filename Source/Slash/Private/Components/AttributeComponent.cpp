// Fill out your copyright notice in the Description page of Project Settings.

#include "Components/AttributeComponent.h"
#include "GameFramework/Actor.h"
#include "Logging/LogMacros.h"


UAttributeComponent::UAttributeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	Gold = 0;
	Souls = 0;
}


void UAttributeComponent::BeginPlay()
{
	Super::BeginPlay();

	InitializeSkills();
	SkillPoints = 0;
}

bool UAttributeComponent::CanLevelUp() const
{
	return Gold >= RequiredGoldToLevelUp && Souls >= RequiredSoulsToLevelUp;
}

void UAttributeComponent::LevelUp()
{
	if (!CanLevelUp()) return;

	Gold -= RequiredGoldToLevelUp;
	Souls -= RequiredSoulsToLevelUp;
	Level++;

	// Tambah atribut karakter
	MaxHealth += MaxHealth * 0.1f;
	Health = MaxHealth;

	StaminaRegenRate += FMath::Clamp(Level * 0.2f, 0.5f, 3.0f);

	MaxStamina += MaxStamina * 0.1f;
	Stamina = MaxStamina;

	// Naikkan kebutuhan soul/gold level berikutnya
	RequiredGoldToLevelUp += 10;
	RequiredSoulsToLevelUp += 10;

	AddSkillPoints(1);
	OnSkillChanged.Broadcast();
	if (ASlashCharacter* SlashChar = Cast<ASlashCharacter>(GetOwner()))
	{
		SlashChar->SetSkillWidgetUI();    // update skill point di UI
	}
}

void UAttributeComponent::AddSkillPoints(int32 Points)
{
	SkillPoints += Points;
	OnSkillChanged.Broadcast();
}

void UAttributeComponent::SetHealthBos(float NewHealth)
{
	Health = FMath::Clamp(NewHealth, 0.f, MaxHealth);
	UE_LOG(LogTemp, Warning, TEXT("AttributeComponent: Health set to %.2f (Clamped between 0 and %.2f)"), Health, MaxHealth);
}

int32 UAttributeComponent::GetSkillPoints()
{
	return SkillPoints;
}

const FSkillData* UAttributeComponent::GetSkillData(ESkillType SkillType) const
{
	const FSkillData* Data = Skills.Find(SkillType);
	if (!Data)
	{
		UE_LOG(LogTemp, Warning, TEXT("Skill %d tidak ditemukan di SkillMap."), static_cast<int32>(SkillType));
		return nullptr;
	}

	return Data;
}

void UAttributeComponent::ReceiveDamage(float Damage)
{
	Health = FMath::Clamp(Health - Damage, 0.f, MaxHealth);
}

void UAttributeComponent::UseStamina(float StaminaCost)
{
	Stamina = FMath::Clamp(Stamina - StaminaCost, 0.f, MaxStamina);
}

float UAttributeComponent::GetHealthPercent()
{
	return Health / MaxHealth;
}

float UAttributeComponent::GetHealth()
{
	return Health;
}

float UAttributeComponent::GetMaxHealth()
{
	return MaxHealth;
}

float UAttributeComponent::GetStaminaPercent()
{
	return Stamina / MaxStamina;
}

float UAttributeComponent::GetStamina()
{
	return Stamina;
}

float UAttributeComponent::GetMaxStamina()
{
	return MaxStamina;
}

float UAttributeComponent::GetStaminaRegen()
{
	return StaminaRegenRate;
}

bool UAttributeComponent::IsAlive()
{
	return Health > 0.f;
}

bool UAttributeComponent::UnlockSkill(ESkillType InSkillType)
{
	if (!Skills.Contains(InSkillType)) return false;

	FSkillData& Skill = Skills[InSkillType];
	// Kondisi penting: Skill.Level harus 0 DAN SkillPoints harus cukup
	if (Skill.Level > 0 || SkillPoints < Skill.UnlockCost)
	{
		UE_LOG(LogTemp, Warning, TEXT("UnlockSkill: Gagal unlock %s. Level: %d, SP: %d, UnlockCost: %d"),
			*UEnum::GetValueAsString(InSkillType), Skill.Level, SkillPoints, Skill.UnlockCost);
		return false;
	}

	Skill.Level = 1;
	SkillPoints -= Skill.UnlockCost;
	OnSkillChanged.Broadcast(); // Ini penting untuk update UI
	UE_LOG(LogTemp, Warning, TEXT("UnlockSkill: %s berhasil di-unlock. Level: %d, SP tersisa: %d"),
		*UEnum::GetValueAsString(InSkillType), Skill.Level, SkillPoints);
	return true;
}

bool UAttributeComponent::UpgradeSkill(ESkillType InSkillType)
{
	if (!Skills.Contains(InSkillType)) return false;

	FSkillData& Skill = Skills[InSkillType];
	if (Skill.Level == 0 || Skill.Level >= 3 || SkillPoints < Skill.GetUpgradeCost()) return false;

	Skill.Level++;
	SkillPoints -= Skill.GetUpgradeCost();

	if (ASlashCharacter* SlashChar = Cast<ASlashCharacter>(GetOwner()))
	{
		SlashChar->SetSkillWidgetUI();
	}
	return true;
}

void UAttributeComponent::SetHealth(float NewHealth)
{
	Health = NewHealth;
}

void UAttributeComponent::SetMaxHealth(float NewMaxHealth)
{
	MaxHealth = NewMaxHealth;
}

void UAttributeComponent::SetStamina(float NewStamina)
{
	Stamina = NewStamina;
}

void UAttributeComponent::SetGold(int32 NewGold)
{
	Gold = NewGold;
}

void UAttributeComponent::SetSouls(int32 NewSouls)
{
	Souls = NewSouls;
}

void UAttributeComponent::SetLevel(int32 NewLevel)
{
	Level = NewLevel;
}

void UAttributeComponent::SetSkillPoints(int32 NewSkillPoints)
{
	SkillPoints = NewSkillPoints;
}

void UAttributeComponent::AddSouls(int32 NumberOfSouls)
{
	Souls += NumberOfSouls;
}

void UAttributeComponent::AddGold(int32 AmountOfGold)
{
	Gold += AmountOfGold;
}

void UAttributeComponent::SetMaxStamina(float NewMaxStamina)
{
	MaxStamina = NewMaxStamina;
}

void UAttributeComponent::SetStaminaRegen(float NewRegenRate)
{
	StaminaRegenRate = NewRegenRate;
}

void UAttributeComponent::SetRequiredGoldToLevelUp(int32 NewGoldCost)
{
	RequiredGoldToLevelUp = NewGoldCost;
}

void UAttributeComponent::SetRequiredSoulsToLevelUp(int32 NewSoulsCost)
{
	RequiredSoulsToLevelUp = NewSoulsCost;
}

void UAttributeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

}

void UAttributeComponent::RegenStamina(float DeltaTime)
{
	Stamina = FMath::Clamp(Stamina + StaminaRegenRate * DeltaTime, 0.f, MaxStamina);
}

void UAttributeComponent::InitializeSkills()
{
	FSkillData Fireball;
	Fireball.DamageLevels = { 75.f, 100.f, 150.f };
	Fireball.CooldownLevels = { 5.f, 5.f, 5.f };
	Fireball.UnlockCost = 1;
	Skills.Add(ESkillType::Fireball, Fireball);

	FSkillData Zap;
	Zap.DamageLevels = { 150.f, 200.f, 300.f };
	Zap.CooldownLevels = { 20.f, 15.f, 10.f };
	Zap.UnlockCost = 3;
	Skills.Add(ESkillType::Zap, Zap);

	FSkillData Heal;
	Heal.HealPercentLevels = { 5.f, 7.f, 12.f };
	Heal.CooldownLevels = { 7.f, 6.f, 5.f };
	Heal.UnlockCost = 2;
	Skills.Add(ESkillType::Heal, Heal);

	FSkillData StopTrap;
	StopTrap.DurationLevels = { 10.f, 15.f, 20.f };
	StopTrap.CooldownLevels = { 30.f, 15.f, 10.f };
	StopTrap.UnlockCost = 2;
	Skills.Add(ESkillType::StopTrap, StopTrap);
}

bool UAttributeComponent::IsSkillOnCooldown(ESkillType InSkillType) const
{
	const bool* bIsInCooldown = SkillInCooldown.Find(InSkillType);
	if (bIsInCooldown && *bIsInCooldown)
	{
		UE_LOG(LogTemp, Warning, TEXT("Skill %s is currently on cooldown."), *UEnum::GetValueAsString(InSkillType));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Skill %s is NOT on cooldown."), *UEnum::GetValueAsString(InSkillType));
	}
	return bIsInCooldown && *bIsInCooldown;
}

void UAttributeComponent::SetSkillOnCooldown(ESkillType InSkillType)
{
	const FSkillData* Skill = GetSkillData(InSkillType);
	if (!Skill || Skill->CooldownLevels.Num() == 0 || Skill->Level == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("Cannot set cooldown for skill %s: Data missing, no cooldown levels, or not unlocked."), *UEnum::GetValueAsString(InSkillType));
		return;
	}

	float CooldownDuration = 0.f;
	if (Skill->CooldownLevels.IsValidIndex(Skill->Level - 1))
	{
		CooldownDuration = Skill->CooldownLevels[Skill->Level - 1];
	}

	// === DEBUG LOG INI PENTING ===
	UE_LOG(LogTemp, Warning, TEXT("Attempting to set cooldown for skill %s with duration: %.2f"), *UEnum::GetValueAsString(InSkillType), CooldownDuration);
	// =============================

	if (CooldownDuration > 0.f)
	{
		SkillInCooldown.Add(InSkillType, true); // Set status cooldown

		FTimerDelegate Delegate;
		Delegate.BindUObject(this, &UAttributeComponent::ClearSkillCooldown, InSkillType);

		GetWorld()->GetTimerManager().SetTimer(
			SkillCooldownTimers.FindOrAdd(InSkillType),
			Delegate,
			CooldownDuration,
			false
		);
		UE_LOG(LogTemp, Warning, TEXT("Skill %s cooldown timer started for %.2f seconds."), *UEnum::GetValueAsString(InSkillType), CooldownDuration);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Cooldown duration for skill %s is 0, not setting timer."), *UEnum::GetValueAsString(InSkillType));
	}

}

void UAttributeComponent::ClearSkillCooldown(ESkillType InSkillType)
{
	SkillInCooldown.Add(InSkillType, false); // Clear status cooldown
	UE_LOG(LogTemp, Warning, TEXT("Skill %s cooldown cleared."), *UEnum::GetValueAsString(InSkillType));
	OnSkillChanged.Broadcast(); // Update UI untuk menunjukkan skill sudah tidak cooldown
}

