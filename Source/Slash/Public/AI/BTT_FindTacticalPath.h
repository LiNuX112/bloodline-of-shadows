// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTT_FindTacticalPath.generated.h"

/**
 * 
 */
UCLASS()
class SLASH_API UBTT_FindTacticalPath : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTT_FindTacticalPath();

protected:
	// Fungsi utama yang dijalankan Behavior Tree
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

private:
	// -- SETTINGAN YANG MUNCUL DI BEHAVIOR TREE --

	// Jarak titik tujuan dari musuh (Misal: 500cm)
	UPROPERTY(EditAnywhere, Category = "AI")
	float Distance = 500.f;

	// Jika TRUE = Cari titik di samping (Strafe). Jika FALSE = Cari titik di belakang (Mundur/Flee).
	UPROPERTY(EditAnywhere, Category = "AI")
	bool bIsStrafing = false;

	// Kunci Blackboard untuk menyimpan hasil lokasi (Biasanya 'TargetLocation')
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector TargetLocationKey;
};