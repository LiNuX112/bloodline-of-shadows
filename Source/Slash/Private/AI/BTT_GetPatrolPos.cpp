// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/BTT_GetPatrolPos.h"
#include "Enemy/Enemy.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AIController.h"

UBTT_GetPatrolPos::UBTT_GetPatrolPos()
{
	NodeName = TEXT("Get Patrol Pos");
}

EBTNodeResult::Type UBTT_GetPatrolPos::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	AEnemy* ControlledEnemy = Cast<AEnemy>(AIController->GetPawn());

	if (ControlledEnemy)
	{
		FVector ResultLocation = FVector::ZeroVector;

		// 1. Cek apakah Musuh punya daftar Patrol Targets?
		// Kita perlu mengekspos PatrolTargets atau buat fungsi getter public di Enemy.h
		// Tapi cara termudah adalah cek fungsi GetNextPatrolTarget()

		AActor* PatrolPoint = ControlledEnemy->GetNextPatrolTarget();

		if (PatrolPoint)
		{
			// KASUS A: Punya jalur patroli -> Ambil lokasinya
			ResultLocation = PatrolPoint->GetActorLocation();
		}
		else
		{
			// KASUS B: Tidak punya jalur patroli -> Pulang ke Spawn Location
			ResultLocation = ControlledEnemy->GetMySpawnLocation();
		}

		// Simpan hasil (Vector) ke Blackboard
		// Pastikan Key yang dipilih di Editor nanti bertipe Vector (misal: TargetLocation)
		OwnerComp.GetBlackboardComponent()->SetValueAsVector(GetSelectedBlackboardKey(), ResultLocation);

		return EBTNodeResult::Succeeded;
	}

	return EBTNodeResult::Failed;
}
