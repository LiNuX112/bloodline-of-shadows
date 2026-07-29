// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/BTT_MeleeAttack.h"
#include "AIController.h"
#include "Enemy/Enemy.h" // Pastikan path ini sesuai dengan lokasi header Enemy.h Anda

UBTT_MeleeAttack::UBTT_MeleeAttack()
{
	NodeName = TEXT("Melee Attack");
}

EBTNodeResult::Type UBTT_MeleeAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// 1. Dapatkan Controller dan Pawn
	AAIController* AIController = OwnerComp.GetAIOwner();
	AEnemy* ControlledEnemy = Cast<AEnemy>(AIController->GetPawn());

	// 2. Jalankan Animasi Serangan
	if (ControlledEnemy)
	{
		// Panggil fungsi Attack yang ada di C++ Enemy Anda.
		// Pastikan fungsi Attack() di Enemy.h sifatnya PUBLIC agar bisa dipanggil disini.
		ControlledEnemy->Attack();
	}

	// 3. PENTING: Lapor ke Bos kalau tugas sudah dikirim
	// Kita return Succeeded DETIK INI JUGA.
	// Kita tidak menunggu animasinya selesai di sini, karena di Behavior Tree 
	// Anda sudah menaruh node "Wait" setelah task ini.
	return EBTNodeResult::Succeeded;
}
