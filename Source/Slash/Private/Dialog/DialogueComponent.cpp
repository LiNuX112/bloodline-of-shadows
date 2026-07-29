// Fill out your copyright notice in the Description page of Project Settings.


#include "Dialog/DialogueComponent.h"
#include "GameFramework/PlayerController.h" // Untuk GetOwningPlayerController
#include "Kismet/GameplayStatics.h"
#include "Characters/SlashCharacter.h"

// Sets default values for this component's properties
UDialogueComponent::UDialogueComponent()
{
	PrimaryComponentTick.bCanEverTick = false; // Dialog Component biasanya tidak perlu Tick

	bIsDialogueActive = false;
	CurrentLineIndex = -1;
}


// Called when the game starts
void UDialogueComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void UDialogueComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UDialogueComponent::StartDialogue(FName SequenceID)
{
	if (bIsDialogueActive) return;

	FDialogueSequence* FoundSequence = nullptr;
	if (SequenceID != NAME_None)
	{
		FoundSequence = AvailableDialogueSequences.FindByPredicate([&](const FDialogueSequence& Seq)
			{
				return Seq.SequenceID == SequenceID;
			});
	}

	if (!FoundSequence && AvailableDialogueSequences.Num() > 0)
	{
		FoundSequence = &AvailableDialogueSequences[0]; // Default ke sequence pertama jika tidak ada ID atau ID tidak ditemukan
	}

	if (FoundSequence && FoundSequence->DialogueLines.Num() > 0)
	{
		CurrentDialogueSequence = *FoundSequence;
		bIsDialogueActive = true;
		CurrentLineIndex = -1; // Mulai dari -1 agar AdvanceDialogue pertama memajukan ke 0

		APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
		if (PlayerController)
		{
			FInputModeUIOnly InputMode;
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PlayerController->SetInputMode(InputMode);
			PlayerController->bShowMouseCursor = true;
		}
		UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: Dialogue started. Sequence ID: %s"), *CurrentDialogueSequence.SequenceID.ToString());

		// Beri jeda singkat sebelum menampilkan baris pertama
		GetWorld()->GetTimerManager().SetTimer(
			AutoAdvanceTimerHandle,
			this,
			&UDialogueComponent::AdvanceDialogue,
			0.1f, // Sedikit jeda (misal 0.1 detik)
			false
		);
		// OnDialogueStarted.Broadcast(CurrentDialogueSequence.DialogueLines[0], true); // Ini akan dipanggil oleh AdvanceDialogue
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: Could not start dialogue. No sequence found or sequence is empty."));
	}
}

void UDialogueComponent::AdvanceDialogue()
{
	if (!bIsDialogueActive) return;

	GetWorld()->GetTimerManager().ClearTimer(AutoAdvanceTimerHandle);

	CurrentLineIndex++;
	if (CurrentDialogueSequence.DialogueLines.IsValidIndex(CurrentLineIndex))
	{
		const FDialogueLine& CurrentLine = CurrentDialogueSequence.DialogueLines[CurrentLineIndex];

		OnDialogueNextLine.Broadcast(CurrentLine);
		UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: Advancing dialogue. Speaker: %s, Text: %s, Type: %d"), *CurrentLine.SpeakerName.ToString(), *CurrentLine.DialogueText.ToString(), static_cast<int32>(CurrentLine.Type));

		if (CurrentLine.Type == EDialogueType::SimpleDialogue)
		{
			if (CurrentLine.DisplayDuration > 0.f)
			{
				GetWorld()->GetTimerManager().SetTimer(
					AutoAdvanceTimerHandle,
					this,
					&UDialogueComponent::AdvanceDialogue,
					CurrentLine.DisplayDuration,
					false
				);
			}
		}
		else if (CurrentLine.Type == EDialogueType::ChoiceDialogue)
		{
			OnChoiceRequired.Broadcast(CurrentLine.Choices);
			UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: Choice dialogue encountered. Waiting for player choice."));
			return; // Tunggu MakeChoice()
		}
		else if (CurrentLine.Type == EDialogueType::SkillUpgradeDialogue)
		{
			APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
			if (PlayerController)
			{
				ASlashCharacter* SlashChar = Cast<ASlashCharacter>(PlayerController->GetPawn());
				if (SlashChar)
				{
					SlashChar->OpenSkillUpgradeOverlay();
					UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: Opening Skill Upgrade UI."));
				}
			}
			return; // Biarkan UI Skill yang menutupnya
		}
		else if (CurrentLine.Type == EDialogueType::QuestDialogue)
		{
			APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
			ASlashCharacter* SlashChar = PlayerController ? Cast<ASlashCharacter>(PlayerController->GetPawn()) : nullptr;

			if (SlashChar && SlashChar->GetQuestComponent())
			{
				if (CurrentLine.bIsQuestOffer)
				{
					// Langsung mem-broadcast event ke Overlay untuk men-trigger logika quest
					OnDialogueQuestOffer.Broadcast(CurrentLine.QuestIDToAffect);
					UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: Offering Quest ID: %s"), *CurrentLine.QuestIDToAffect.ToString());
				}
				else if (CurrentLine.bIsQuestCompletion)
				{
					// Langsung mem-broadcast event ke Overlay
					OnDialogueQuestCompletionAttempt.Broadcast(CurrentLine.QuestIDToAffect);
					UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: Attempting Quest Completion for ID: %s"), *CurrentLine.QuestIDToAffect.ToString());
				}
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("DialogueComponent: QuestDialogue encountered but Player or QuestComponent is NULL."));
			}
			if (CurrentLine.DisplayDuration > 0.f)
			{
				GetWorld()->GetTimerManager().SetTimer(
					AutoAdvanceTimerHandle,
					this,
					&UDialogueComponent::AdvanceDialogue,
					CurrentLine.DisplayDuration,
					false
				);
			}
		}
	}
	else
	{
		EndDialogue();
	}
}

void UDialogueComponent::EndDialogue()
{
	GetWorld()->GetTimerManager().ClearTimer(AutoAdvanceTimerHandle);
	bIsDialogueActive = false;
	CurrentLineIndex = -1;
	// CurrentDialogueSequence = FDialogueSequence(); // Reset sequence

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (PlayerController)
	{
		// Kembalikan input mode ke Game Only
		PlayerController->bShowMouseCursor = false;
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
	OnDialogueEnded.Broadcast();
	UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: Dialogue ended."));
}

void UDialogueComponent::MakeChoice(int32 ChoiceIndex)
{
	if (!bIsDialogueActive || !GetCurrentDialogueSequence().DialogueLines.IsValidIndex(GetCurrentLineIndex()))
	{
		UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: MakeChoice called but dialogue not active or invalid line index."));
		return;
	}

	const FDialogueLine& CurrentLine = GetCurrentDialogueSequence().DialogueLines[GetCurrentLineIndex()];

	if (CurrentLine.Type == EDialogueType::ChoiceDialogue && CurrentLine.Choices.IsValidIndex(ChoiceIndex))
	{
		const FDialogueChoice& ChosenChoice = CurrentLine.Choices[ChoiceIndex];
		UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: Player chose: %s. Next Sequence ID: %s"), *ChosenChoice.ChoiceText.ToString(), *ChosenChoice.NextSequenceID.ToString());

		// Ambil NextSequenceID sebelum dialog diakhiri
		FName NextSequenceID = ChosenChoice.NextSequenceID;
		FName QuestToAffect = CurrentLine.QuestIDToAffect; // Simpan juga QuestIDToAffect dari baris ChoiceDialogue

		// --- LOGIKA BARU UNTUK MEMULAI QUEST SAAT MEMILIH 'YA' ---
		if (NextSequenceID == FName("QuestAccepted_FindTheLocation") && QuestToAffect != NAME_None)
		{
			// Ini adalah pilihan "Terima Quest". Panggil delegate untuk memulai quest.
			OnDialogueQuestOffer.Broadcast(QuestToAffect);
			UE_LOG(LogTemp, Warning, TEXT("DialogueComponent: Player chose to accept quest '%s'."), *QuestToAffect.ToString());
		}
		// --------------------------------------------------------

		EndDialogue();

		if (NextSequenceID != NAME_None)
		{
			StartDialogue(NextSequenceID);
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("DialogueComponent: MakeChoice called with invalid choice index or not a choice dialogue."));
	}
}

