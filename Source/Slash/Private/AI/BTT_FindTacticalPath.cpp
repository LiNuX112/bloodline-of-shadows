// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/BTT_FindTacticalPath.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AIController.h"
#include "GameFramework/Character.h"
#include "NavigationSystem.h" // WAJIB: Pastikan module "NavigationSystem" ada di Build.cs
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"

UBTT_FindTacticalPath::UBTT_FindTacticalPath()
{
	NodeName = TEXT("Find Tactical Path");
}

EBTNodeResult::Type UBTT_FindTacticalPath::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// 1. Dapatkan Controller dan Pawn (Musuh)
	AAIController* AIController = OwnerComp.GetAIOwner();
	APawn* ControlledPawn = AIController ? AIController->GetPawn() : nullptr;

	if (!ControlledPawn) return EBTNodeResult::Failed;

	// 2. Dapatkan Lokasi Pemain (Target) dari Blackboard
	// Asumsi: Key utama Blackboard Anda bernama "TargetActor"
	UObject* TargetObject = OwnerComp.GetBlackboardComponent()->GetValueAsObject(GetSelectedBlackboardKey());
	AActor* TargetActor = Cast<AActor>(TargetObject);

	if (!TargetActor) return EBTNodeResult::Failed;

	// 3. Persiapan Matematika Vektor
	FVector Origin = ControlledPawn->GetActorLocation();
	FVector TargetLoc = TargetActor->GetActorLocation();
	FVector DirectionToTarget = (TargetLoc - Origin).GetSafeNormal(); // Arah Musuh ke Pemain
	FVector ResultLocation = Origin;

	// 4. Logika STRAFE vs FLEE
	if (bIsStrafing)
	{
		// -- LOGIKA STRAFE (MELEE) --
		// Putar arah 90 derajat (Kanan) atau -90 derajat (Kiri) secara acak
		float RandomAngle = FMath::RandBool() ? 90.f : -90.f;
		FVector StrafeDir = DirectionToTarget.RotateAngleAxis(RandomAngle, FVector::UpVector);

		ResultLocation = Origin + (StrafeDir * Distance);
	}
	else
	{
		// -- LOGIKA FLEE / RETREAT (RANGE) --
		// Kebalikan arah dari pemain (Mundur)
		FVector FleeDir = -DirectionToTarget;

		ResultLocation = Origin + (FleeDir * Distance);
	}

	// 5. Validasi ke NavMesh (Pastikan titiknya bisa diinjak, bukan di jurang/tembok)
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (NavSys)
	{
		FNavLocation NavLoc;
		// Cari titik valid di radius 200cm dari hasil hitungan tadi
		if (NavSys->ProjectPointToNavigation(ResultLocation, NavLoc, FVector(200.f)))
		{
			// SUKSES: Simpan koordinat X,Y,Z ke Blackboard Key "TargetLocation"
			// Pastikan di Editor nanti Anda set 'TargetLocationKey' ini ke key vector tujuan move
			OwnerComp.GetBlackboardComponent()->SetValueAsVector(TargetLocationKey.SelectedKeyName, NavLoc.Location);
			return EBTNodeResult::Succeeded;
		}
	}

	return EBTNodeResult::Failed;
}