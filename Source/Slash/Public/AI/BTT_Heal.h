// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTT_Heal.generated.h"

/**
 * 
 */
UCLASS()
class SLASH_API UBTT_Heal : public UBTTaskNode
{
	GENERATED_BODY()
	
public:
	UBTT_Heal();

	// Fungsi yang dijalankan saat Task dimulai
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	// Fungsi yang dijalankan setiap frame (untuk nambah darah bertahap)
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

protected:
	// Berapa HP yang nambah per detik?
	UPROPERTY(EditAnywhere, Category = "Heal")
	float HealAmountPerSec = 10.f;

	// Sampai berapa persen dia healing? (0.5 = 50%)
	UPROPERTY(EditAnywhere, Category = "Heal")
	float TargetHealthPercentage = 0.5f;
};
