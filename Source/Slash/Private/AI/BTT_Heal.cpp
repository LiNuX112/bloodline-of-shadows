// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/BTT_Heal.h"
#include "AIController.h"
#include "GameFramework/Character.h"
#include "Components/AttributeComponent.h"
#include "Characters/BaseCharacter.h" // Sesuaikan dengan header karakter musuh Anda

UBTT_Heal::UBTT_Heal()
{
	NodeName = TEXT("Regenerate Health");
	bNotifyTick = true; // PENTING: Agar fungsi TickTask dijalankan
}

EBTNodeResult::Type UBTT_Heal::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController) return EBTNodeResult::Failed;

	ABaseCharacter* ControlledPawn = Cast<ABaseCharacter>(AIController->GetPawn());
	if (!ControlledPawn) return EBTNodeResult::Failed;

	UAttributeComponent* Attributes = ControlledPawn->GetAttributeComponent();
	if (!Attributes) return EBTNodeResult::Failed;

	// Cek apakah darah sudah penuh/cukup sebelum mulai?
	float CurrentHealth = Attributes->GetHealth();
	float MaxHealth = Attributes->GetMaxHealth();
	float TargetHealth = MaxHealth * TargetHealthPercentage;

	if (CurrentHealth >= TargetHealth)
	{
		return EBTNodeResult::Succeeded; // Tidak perlu healing
	}

	// Opsional: Mainkan animasi healing di sini jika ada
	// ControlledPawn->PlayHealAnimation(); 

	// Return InProgress agar masuk ke TickTask
	return EBTNodeResult::InProgress;
}

void UBTT_Heal::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	ABaseCharacter* ControlledPawn = Cast<ABaseCharacter>(AIController->GetPawn());

	if (ControlledPawn)
	{
		UAttributeComponent* Attributes = ControlledPawn->GetAttributeComponent();
		if (Attributes)
		{
			// 1. Hitung jumlah heal frame ini
			float HealAmount = HealAmountPerSec * DeltaSeconds;

			// 2. Gunakan ReceiveDamage negatif untuk nambah darah (Sesuai kode AttributeComponent Anda)
			// AttributeComponent.cpp: Health = FMath::Clamp(Health - Damage, ...);
			// Jadi (-Damage) = (+Health)
			Attributes->ReceiveDamage(-HealAmount);

			// 3. Cek apakah target tercapai?
			float CurrentHealth = Attributes->GetHealth();
			float MaxHealth = Attributes->GetMaxHealth();
			float TargetHealth = MaxHealth * TargetHealthPercentage;

			if (CurrentHealth >= TargetHealth)
			{
				// Selesai Healing
				FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
			}
		}
	}
}