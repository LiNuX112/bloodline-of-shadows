// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTT_SetBoolValue.generated.h"

/**
 * 
 */
UCLASS()
class SLASH_API UBTT_SetBoolValue : public UBTTask_BlackboardBase
{
	GENERATED_BODY()
	
public:
	UBTT_SetBoolValue();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

private:
	// Centang ini jika ingin nilai TRUE, Kosongkan jika ingin FALSE.
	UPROPERTY(EditAnywhere, Category = "AI")
	bool bValueToSet = false;
};
