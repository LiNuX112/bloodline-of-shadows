// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/BTT_RangedAttack.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Enemy/Enemy.h" 
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/KismetMathLibrary.h" // Menggunakan library matematika untuk rotasi yang akurat

UBTT_RangedAttack::UBTT_RangedAttack()
{
	NodeName = "Archer Ranged Attack";
	bNotifyTick = true; // PENTING: Agar fungsi TickTask dijalankan (untuk nunggu animasi)
}

EBTNodeResult::Type UBTT_RangedAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController) return EBTNodeResult::Failed;

	AEnemy* Enemy = Cast<AEnemy>(AIController->GetPawn());
	if (!Enemy) return EBTNodeResult::Failed;

	// Ambil Target Actor dari Blackboard
	AActor* TargetActor = Cast<AActor>(OwnerComp.GetBlackboardComponent()->GetValueAsObject(GetSelectedBlackboardKey()));
	if (!TargetActor) return EBTNodeResult::Failed;

	// === LOGIKA 1: CEK JALUR TEMBAK (Line of Sight) ===
	FVector Start = Enemy->GetActorLocation();
	FVector End = TargetActor->GetActorLocation();

	// Naikkan sedikit Z-nya (biar trace setinggi dada/kepala, jangan di kaki)
	Start.Z += 50.f;
	End.Z += 50.f;

	FHitResult HitResult;
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(Enemy); // Abaikan diri sendiri

	// Lakukan Sphere Trace 
	bool bHit = UKismetSystemLibrary::SphereTraceSingle(
		this,
		Start,
		End,
		ProjectileRadius,
		UEngineTypes::ConvertToTraceType(ECC_Visibility), // Channel Visibility
		false, // Trace Complex
		ActorsToIgnore,
		EDrawDebugTrace::None, // Ubah ke 'ForDuration' jika ingin debug visual
		HitResult,
		true
	);

	// Jika kena sesuatu, DAN yang kena itu BUKAN TargetActor
	if (bHit && HitResult.GetActor() != TargetActor)
	{
		// TERHALANG TEMBOK / TEMAN!
		// Return Failed -> Behavior Tree akan lanjut ke node Reposition
		return EBTNodeResult::Failed;
	}

	// === LOGIKA 2: EKSEKUSI SERANGAN (Jalur Bersih) ===

	// A. Putar badan menghadap target menggunakan Math Library (Lebih stabil)
	FRotator LookAtRot = UKismetMathLibrary::FindLookAtRotation(Enemy->GetActorLocation(), TargetActor->GetActorLocation());
	LookAtRot.Pitch = 0.f; // Jaga agar tetap tegak
	LookAtRot.Roll = 0.f;
	Enemy->SetActorRotation(LookAtRot);

	// B. Jalankan animasi serangan
	Enemy->RangedAttack(); // Fungsi di AEnemy yang kita buat tadi

	// C. Return InProgress (Jangan selesai dulu, tunggu animasi di TickTask)
	return EBTNodeResult::InProgress;
}

void UBTT_RangedAttack::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	AEnemy* Enemy = Cast<AEnemy>(AIController->GetPawn());

	if (Enemy)
	{
		// Cek apakah Enemy masih menyerang?
		// Fungsi IsAttacking() ini mengecek ActionState == Attacking
		if (!Enemy->IsAttacking())
		{
			// Jika sudah FALSE (artinya animasi selesai/Notify reset state), Task Selesai.
			FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		}
	}
}