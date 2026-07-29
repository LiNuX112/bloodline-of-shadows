// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "BossAIController.generated.h"

class UBehaviorTree; // Forward declaration
class UBlackboardData;
/**
 * 
 */
UCLASS()
class SLASH_API ABossAIController : public AAIController
{
	GENERATED_BODY()
	
public:
	ABossAIController();

protected:
	/*virtual void BeginPlay() override;*/

	virtual void OnPossess(APawn* InPawn) override;

	// === TAMBAHKAN INI ===
	// Properti untuk menetapkan Behavior Tree yang akan dijalankan oleh controller ini
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	UBehaviorTree* BehaviorTreeAsset;

	// Properti untuk menetapkan Blackboard Data yang akan digunakan oleh Behavior Tree
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	UBlackboardData* BlackboardDataAsset;
	// =====================
};
