// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTT_RangedAttack.generated.h"

/**
 * 
 */
UCLASS()
class SLASH_API UBTT_RangedAttack : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
	
public:
	UBTT_RangedAttack();

protected:
	// Fungsi utama yang dijalankan saat Task dimulai
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	// Fungsi yang dijalankan setiap frame (untuk menunggu animasi selesai)
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	// Radius trace untuk cek halangan (sebesar ukuran panah/projectile)
	UPROPERTY(EditAnywhere, Category = "Combat")
	float ProjectileRadius = 15.f;
};
