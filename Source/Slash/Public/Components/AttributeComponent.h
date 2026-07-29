// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Characters/SlashCharacter.h"
#include "Skill/SkillType.h"
#include "Skill/SkillDataStruct.h"
#include "AttributeComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSkillChanged);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SLASH_API UAttributeComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UAttributeComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	void RegenStamina(float DeltaTime);
	void InitializeSkills();
	bool IsSkillOnCooldown(ESkillType InSkillType) const;
	void SetSkillOnCooldown(ESkillType InSkillType);
	void ClearSkillCooldown(ESkillType InSkillType);

	UFUNCTION(BlueprintCallable)
	void ReceiveDamage(float Damage);

	UFUNCTION(BlueprintCallable)
	bool IsAlive();

	UFUNCTION(BlueprintCallable)
	bool CanLevelUp() const;

	UFUNCTION(BlueprintCallable)
	void LevelUp();

	UFUNCTION(BlueprintCallable)
	void AddSkillPoints(int32 Points);

	UFUNCTION(BlueprintCallable)
	void SetHealthBos(float NewHealth);

	UFUNCTION(BlueprintCallable)
	void SetHealth(float NewHealth);

	UFUNCTION(BlueprintCallable)
	void SetMaxHealth(float NewMaxHealth);

	UFUNCTION(BlueprintCallable)
	void SetStamina(float NewStamina);

	UFUNCTION(BlueprintCallable)
	void SetGold(int32 NewGold);

	UFUNCTION(BlueprintCallable)
	void SetSouls(int32 NewSouls);

	UFUNCTION(BlueprintCallable)
	void SetLevel(int32 NewLevel);

	UFUNCTION(BlueprintCallable)
	void SetSkillPoints(int32 NewSkillPoints);

	UFUNCTION(BlueprintCallable)
	void SetMaxStamina(float NewMaxStamina);

	UFUNCTION(BlueprintCallable)
	void SetStaminaRegen(float NewRegenRate);

	UFUNCTION(BlueprintCallable)
	void SetRequiredGoldToLevelUp(int32 NewGoldCost);

	UFUNCTION(BlueprintCallable)
	void SetRequiredSoulsToLevelUp(int32 NewSoulsCost);

	const FSkillData* GetSkillData(ESkillType SkillType) const;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly)
	int32 SkillPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<ESkillType, FSkillData> Skills;

	UPROPERTY(BlueprintAssignable, Category = "Skill")
	FOnSkillChanged OnSkillChanged;
protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 Level = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 RequiredGoldToLevelUp = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 RequiredSoulsToLevelUp = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor Attributes")
	float Health;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor Attributes")
	float MaxHealth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor Attributes")
	float Stamina;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Actor Attributes")
	float MaxStamina;

	UPROPERTY()
	TMap<ESkillType, FTimerHandle> SkillCooldownTimers;

	UPROPERTY()
	TMap<ESkillType, bool> SkillInCooldown;

private:
	// Current health

	UPROPERTY(EditAnywhere, Category = "Actor Attributes")
	int32 Gold;

	UPROPERTY(EditAnywhere, Category = "Actor Attributes")
	int32 Souls;

	UPROPERTY(EditAnywhere, Category = "Actor Attributes")
	float DodgeCost = 14.f;

	UPROPERTY(EditAnywhere, Category = "Actor Attributes")
	float StaminaRegenRate = 8.f;

public:
	void UseStamina(float StaminaCost);
	float GetHealthPercent();
	float GetHealth();
	float GetMaxHealth();
	float GetStaminaPercent();
	float GetStamina();
	float GetMaxStamina();
	float GetStaminaRegen();
	int32 GetSkillPoints();
	bool UnlockSkill(ESkillType InSkillType);
	bool UpgradeSkill(ESkillType InSkillType);
	void AddSouls(int32 NumberOfSouls);
	void AddGold(int32 AmountOfGold);
	FORCEINLINE float GetHealth() const { return Health; }
	FORCEINLINE float GetMaxHealth() const { return MaxHealth; }
	FORCEINLINE float GetMaxStamina() const { return MaxStamina; }
	FORCEINLINE int32 GetGold() const { return Gold; }
	FORCEINLINE int32 GetSouls() const { return Souls; }
	FORCEINLINE float GetDodgeCost() const { return DodgeCost; }
	FORCEINLINE float GetStaminaRegen() const { return Stamina; }
	FORCEINLINE float GetStamina() const { return Stamina; }
	FORCEINLINE int32 GetLevel() const { return Level; }
	FORCEINLINE int32 GetRequiredGoldToLevelUp() const { return RequiredGoldToLevelUp; }
	FORCEINLINE int32 GetRequiredSoulsToLevelUp() const { return RequiredSoulsToLevelUp; }
	FORCEINLINE int32 GetSkillPoints() const { return SkillPoints;  }
};
