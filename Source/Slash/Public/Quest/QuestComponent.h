// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "QuestTypes.h"
#include "QuestComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestStatusChanged, FQuestData, Quest); // Ketika status quest berubah (active, completed)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnObjectiveProgress, FName, QuestID, FName, ObjectiveID); // Ketika objektif mengalami progres
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnActiveQuestsUpdated); // Ketika daftar quest aktif berubah (untuk refresh UI)

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SLASH_API UQuestComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UQuestComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void RestoreQuestData(const TArray<FQuestData>& SavedActiveQuests, const TArray<FName>& SavedCompletedIDs);

	// Fungsi untuk memulai quest
	UFUNCTION(BlueprintCallable, Category = "Quest")
	bool StartQuest(FQuestData QuestToStart);

	// Fungsi untuk menyelesaikan objektif quest (dipanggil dari luar)
	UFUNCTION(BlueprintCallable, Category = "Quest")
	void CompleteObjective(EQuestObjectiveType Type, FName TargetTag, int32 Amount = 1);

	// Fungsi untuk memeriksa dan menyelesaikan quest jika semua objektif selesai
	UFUNCTION(BlueprintCallable, Category = "Quest")
	bool TryCompleteQuest(FName QuestID); // Akan return true jika berhasil diselesaikan

	// Fungsi untuk mendapatkan quest aktif (untuk UI)
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	TArray<FQuestData> GetActiveQuests() const { return ActiveQuests; }

	// Fungsi untuk mendapatkan Main Quest yang aktif
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	FQuestData GetActiveMainQuest() const; // Mengembalikan quest kosong jika tidak ada

	// Fungsi untuk mendapatkan Side Quests yang aktif
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	TArray<FQuestData> GetActiveSideQuests() const;

	// Fungsi untuk memeriksa status quest
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	EQuestStatus GetQuestStatus(FName QuestID) const;

	// Fungsi untuk mengecek apakah quest pernah diselesaikan
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	bool HasCompletedQuest(FName QuestID) const;

	// Delegates
	UPROPERTY(BlueprintAssignable, Category = "Quest Events")
	FOnQuestStatusChanged OnQuestStatusChanged;

	UPROPERTY(BlueprintAssignable, Category = "Quest Events")
	FOnObjectiveProgress OnObjectiveProgress;

	UPROPERTY(BlueprintAssignable, Category = "Quest Events")
	FOnActiveQuestsUpdated OnActiveQuestsUpdated;

	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool IsObjectiveCompleted(FName QuestID, FName ObjectiveID) const;
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest State")
	TArray<FQuestData> ActiveQuests; // Quest yang sedang aktif

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest State")
	TArray<FName> CompletedQuestsIDs; // ID Quest yang sudah pernah diselesaikan (untuk cek bRepeatable)

	// Reward Player
	void GrantRewards(const FQuestReward& Rewards);

		
};
