// Fill out your copyright notice in the Description page of Project Settings.


#include "Quest/QuestComponent.h"
#include "Characters/SlashCharacter.h" // Untuk akses ke player dan AttributeComponent
#include "Components/AttributeComponent.h" // Untuk memberikan reward
#include "Kismet/GameplayStatics.h" // Untuk mendapatkan PlayerCharacter

UQuestComponent::UQuestComponent()
{
	PrimaryComponentTick.bCanEverTick = false;


}


bool UQuestComponent::IsObjectiveCompleted(FName QuestID, FName ObjectiveID) const
{
	for (const FQuestData& Quest : ActiveQuests)
	{
		if (Quest.QuestID == QuestID)
		{
			for (const FQuestObjectiveData& Obj : Quest.Objectives)
			{
				if (Obj.ObjectiveID == ObjectiveID)
				{
					return Obj.bIsCompleted;
				}
			}
		}
	}
	// Cek juga di completed quests jika perlu
	return false;
}

void UQuestComponent::BeginPlay()
{
	Super::BeginPlay();


	
}

void UQuestComponent::RestoreQuestData(const TArray<FQuestData>& SavedActiveQuests, const TArray<FName>& SavedCompletedIDs)
{
	ActiveQuests = SavedActiveQuests;
	CompletedQuestsIDs = SavedCompletedIDs;

	// Opsional: Jika Anda ingin memicu update UI setelah load
	OnActiveQuestsUpdated.Broadcast();
}

void UQuestComponent::GrantRewards(const FQuestReward& Rewards)
{
	ASlashCharacter* Player = Cast<ASlashCharacter>(GetOwner());
	if (Player && Player->GetAttributeComponent())
	{
		Player->GetAttributeComponent()->AddGold(Rewards.GoldReward);
		Player->GetAttributeComponent()->AddSouls(Rewards.SoulsReward);
		// Logika untuk memberikan item atau skill points juga di sini
		UE_LOG(LogTemp, Warning, TEXT("QuestComponent: Player received rewards - Gold: %d, Souls: %d"), Rewards.GoldReward, Rewards.SoulsReward);
	}
}


void UQuestComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);


}

bool UQuestComponent::StartQuest(FQuestData QuestToStart)
{
	if (GetQuestStatus(QuestToStart.QuestID) != EQuestStatus::NotStarted)
	{
		UE_LOG(LogTemp, Warning, TEXT("QuestComponent: Cannot start quest '%s'. Status is not NotStarted."), *QuestToStart.QuestID.ToString());
		return false;
	}

	// Periksa apakah quest sudah pernah diselesaikan dan tidak repeatable
	if (!QuestToStart.bIsMainQuest && !QuestToStart.bRepeatable && HasCompletedQuest(QuestToStart.QuestID))
	{
		UE_LOG(LogTemp, Warning, TEXT("QuestComponent: Cannot start repeatable side quest '%s'. Already completed."), *QuestToStart.QuestID.ToString());
		return false;
	}

	// Periksa prerequisites
	for (FName PrereqQuestID : QuestToStart.Prerequisites)
	{
		if (GetQuestStatus(PrereqQuestID) != EQuestStatus::Completed)
		{
			UE_LOG(LogTemp, Warning, TEXT("QuestComponent: Cannot start quest '%s'. Prerequisite '%s' not completed."), *QuestToStart.QuestID.ToString(), *PrereqQuestID.ToString());
			return false;
		}
	}

	// <<< PERBAIKAN: Pastikan pembaruan UI untuk penggantian Main Quest terjadi dengan rapi >>>
	bool bOldMainQuestReplaced = false;
	if (QuestToStart.bIsMainQuest)
	{
		FQuestData OldMainQuest = GetActiveMainQuest();
		if (OldMainQuest.QuestID != NAME_None)
		{
			OldMainQuest.Status = EQuestStatus::Completed;
			CompletedQuestsIDs.Add(OldMainQuest.QuestID);
			ActiveQuests.Remove(OldMainQuest);
			OnQuestStatusChanged.Broadcast(OldMainQuest); // Notifikasi quest lama selesai
			UE_LOG(LogTemp, Warning, TEXT("QuestComponent: Replaced old Main Quest '%s' with new quest."), *OldMainQuest.QuestID.ToString());
			bOldMainQuestReplaced = true;
		}
	}
	// <<<------------------------------------------------------------------------------------->>>

	QuestToStart.Status = EQuestStatus::Active;
	ActiveQuests.Add(QuestToStart);
	OnQuestStatusChanged.Broadcast(QuestToStart); // Notifikasi quest baru dimulai

	// <<< PENTING: Panggil OnActiveQuestsUpdated HANYA SEKALI setelah semua perubahan >>>
	// Ini memastikan UI diupdate setelah kedua quest (lama dihapus, baru ditambahkan) sudah stabil
	OnActiveQuestsUpdated.Broadcast();
	// <<<--------------------------------------------------------------------------->>>

	UE_LOG(LogTemp, Warning, TEXT("QuestComponent: Quest '%s' started."), *QuestToStart.QuestID.ToString());
	return true;
}

void UQuestComponent::CompleteObjective(EQuestObjectiveType Type, FName TargetTag, int32 Amount)
{
	for (FQuestData& Quest : ActiveQuests)
	{
		if (Quest.Status == EQuestStatus::Active)
		{
			for (FQuestObjectiveData& Objective : Quest.Objectives)
			{
				if (!Objective.bIsCompleted && Objective.Type == Type && (Objective.TargetTag == TargetTag || TargetTag == NAME_None))
				{
					Objective.Progress(Amount);
					OnObjectiveProgress.Broadcast(Quest.QuestID, Objective.ObjectiveID);
					UE_LOG(LogTemp, Warning, TEXT("QuestComponent: Progressed objective '%s' for quest '%s'. Current: %d/%d"),
						*Objective.ObjectiveID.ToString(), *Quest.QuestID.ToString(), Objective.CurrentCount, Objective.RequiredCount);

					// Coba selesaikan quest jika objektif ini melengkapi semua yang lain
					if (Quest.AreAllObjectivesCompleted())
					{
						TryCompleteQuest(Quest.QuestID);
					}
					return; // Hanya progress satu objektif per panggilan
				}
			}
		}
	}
}

bool UQuestComponent::TryCompleteQuest(FName QuestID)
{
	for (int32 i = 0; i < ActiveQuests.Num(); ++i)
	{
		FQuestData& Quest = ActiveQuests[i];
		if (Quest.QuestID == QuestID && Quest.Status == EQuestStatus::Active)
		{
			if (Quest.AreAllObjectivesCompleted())
			{
				Quest.Status = EQuestStatus::Completed;
				GrantRewards(Quest.Rewards);
				CompletedQuestsIDs.Add(Quest.QuestID); // Tambahkan ke daftar quest yang sudah selesai

				OnQuestStatusChanged.Broadcast(Quest);

				// Hapus dari ActiveQuests atau biarkan hingga pemain menyerahkan quest ke NPC
				// Untuk saat ini, kita akan menghapusnya dari active quests setelah selesai
				ActiveQuests.RemoveAt(i);
				OnActiveQuestsUpdated.Broadcast(); // Update UI

				// Trigger unlocking next quests (ini bisa dilakukan di GameMode atau QuestGiver NPC)
				UE_LOG(LogTemp, Warning, TEXT("QuestComponent: Quest '%s' completed."), *QuestID.ToString());
				return true;
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("QuestComponent: Quest '%s' not all objectives completed. Cannot complete yet."), *QuestID.ToString());
			}
		}
	}
	return false;
}

FQuestData UQuestComponent::GetActiveMainQuest() const
{
	for (const FQuestData& Quest : ActiveQuests)
	{
		if (Quest.bIsMainQuest)
		{
			return Quest;
		}
	}
	return FQuestData();
}

TArray<FQuestData> UQuestComponent::GetActiveSideQuests() const
{
	TArray<FQuestData> SideQuests;
	for (const FQuestData& Quest : ActiveQuests)
	{
		if (!Quest.bIsMainQuest)
		{
			SideQuests.Add(Quest);
		}
	}
	return SideQuests;
}

bool UQuestComponent::HasCompletedQuest(FName QuestID) const
{
	return CompletedQuestsIDs.Contains(QuestID);
}

EQuestStatus UQuestComponent::GetQuestStatus(FName QuestID) const
{
	for (const FQuestData& Quest : ActiveQuests)
	{
		if (Quest.QuestID == QuestID)
		{
			return Quest.Status;
		}
	}
	// Periksa juga di quest yang sudah selesai
	if (HasCompletedQuest(QuestID))
	{
		return EQuestStatus::Completed;
	}
	return EQuestStatus::NotStarted;
}
