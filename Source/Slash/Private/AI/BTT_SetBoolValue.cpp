// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/BTT_SetBoolValue.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTT_SetBoolValue::UBTT_SetBoolValue()
{
	// Nama default yang muncul di Behavior Tree
	NodeName = TEXT("Set Bool Value");
}

EBTNodeResult::Type UBTT_SetBoolValue::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// Ambil referensi Blackboard
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

	if (Blackboard)
	{
		// Set nilai sesuai dengan Key yang dipilih dan Boolean yang disetting di Editor
		Blackboard->SetValueAsBool(GetSelectedBlackboardKey(), bValueToSet);

		return EBTNodeResult::Succeeded;
	}

	return EBTNodeResult::Failed;
}
