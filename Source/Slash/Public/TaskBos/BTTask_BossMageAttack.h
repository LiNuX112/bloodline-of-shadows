// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_BossMageAttack.generated.h"

class UAnimMontage; // Forward declaration
class AFireballProjectile; // Proyektil yang akan ditembakkan bos
class ABossCharacter; // Untuk casting ke BossCharacter
class ABossAIController;
/**
 * 
 */
UCLASS()
class SLASH_API UBTTask_BossMageAttack : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_BossMageAttack();

protected:
	// Fungsi utama yang dieksekusi oleh Task
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	// Callback ketika Anim Montage selesai diputar
	UFUNCTION()
	void OnMontageEnded(UAnimMontage* Montage, bool bInterrupted);

public:
	// Properti yang bisa diedit di Behavior Tree Task
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	UAnimMontage* AttackMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	TSubclassOf<AFireballProjectile> BossProjectileClass; // Proyektil yang akan ditembakkan

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	FName ProjectileSpawnSocket = FName("hand_r"); // Socket dari mana proyektil akan muncul

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float AttackDamage = 50.f; // Damage yang diberikan proyektil bos
};
