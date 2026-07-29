// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DialogTypes.h"
#include "DialogueComponent.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDialogueStarted, const FDialogueLine&, CurrentLine, bool, bIsFirstLine);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueNextLine, const FDialogueLine&, CurrentLine);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDialogueEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChoiceRequired, const TArray<FDialogueChoice>&, Choices);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueQuestOffer, FName, QuestID); // Dipicu saat NPC menawarkan quest
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueQuestCompletionAttempt, FName, QuestID); // Dipicu saat pemain mencoba menyelesaikan quest

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SLASH_API UDialogueComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UDialogueComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Fungsi untuk memulai dialog dengan NPC ini
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void StartDialogue(FName SequenceID = NAME_None); // Jika NAME_None, ambil yang pertama

	// Fungsi untuk memajukan dialog ke baris berikutnya
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void AdvanceDialogue();

	// Fungsi untuk mengakhiri dialog
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void EndDialogue();

	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void MakeChoice(int32 ChoiceIndex);

	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool IsDialogueActive() const { return bIsDialogueActive; }

	UFUNCTION(BlueprintPure, Category = "Dialogue")
	const FDialogueSequence& GetCurrentDialogueSequence() const { return CurrentDialogueSequence; }

	UFUNCTION(BlueprintPure, Category = "Dialogue")
	int32 GetCurrentLineIndex() const { return CurrentLineIndex; }

	// Delegate yang bisa di-bind oleh HUD atau sistem lain
	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnDialogueStarted OnDialogueStarted;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnDialogueNextLine OnDialogueNextLine;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnDialogueEnded OnDialogueEnded;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnChoiceRequired OnChoiceRequired; // Delegate BARU

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnDialogueQuestOffer OnDialogueQuestOffer; // Delegate BARU

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnDialogueQuestCompletionAttempt OnDialogueQuestCompletionAttempt; // Delegate BARU

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue Data")
	TArray<FDialogueSequence> AvailableDialogueSequences; // Daftar urutan dialog yang bisa diakses NPC ini

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dialogue State")
	FDialogueSequence CurrentDialogueSequence; // Urutan dialog yang sedang aktif

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dialogue State")
	int32 CurrentLineIndex; // Indeks baris dialog yang sedang ditampilkan

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dialogue State")
	bool bIsDialogueActive; // Apakah dialog sedang berlangsung

	FTimerHandle AutoAdvanceTimerHandle; // Timer untuk dialog otomatis
};
