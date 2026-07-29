// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/SlashOverlay.h"
#include "Components/CanvasPanel.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Button.h" // untuk UButton
#include "Kismet/GameplayStatics.h"
#include "Characters/SlashCharacter.h" // untuk ASlashCharacter
#include "Components/AttributeComponent.h" // untuk UAttributeComponent
#include "Dialog/DialogueComponent.h"
#include "Components/HorizontalBox.h"
#include "Quest/QuestComponent.h"
#include "Kismet/KismetTextLibrary.h"

void USlashOverlay::SetHealtBarPercent(float Percent)
{
	if (HealtProgressBar)
	{
		HealtProgressBar->SetPercent(Percent);
	}
}

void USlashOverlay::SetStaminaBarPercent(float Percent)
{
	if (StaminaProgressBar)
	{
		StaminaProgressBar->SetPercent(Percent);
	}
}

void USlashOverlay::SetHealtAndMaxHealt(float Healt, float MaxHealt)
{
	if (HealtText)
	{
		// Ubah %d menjadi %.0f atau %.2f jika ingin desimal
		const FString String = FString::Printf(TEXT("%.0f"), Healt); // Bulatkan ke integer terdekat
		const FText Text = FText::FromString(String);
		HealtText->SetText(Text);
	}
	if (MaxHealtText)
	{
		// Ubah %d menjadi %.0f atau %.2f jika ingin desimal
		const FString String = FString::Printf(TEXT("%.0f"), MaxHealt); // Bulatkan ke integer terdekat
		const FText Text = FText::FromString(String);
		MaxHealtText->SetText(Text);
	}
}

void USlashOverlay::StaminaAndMaxStamina(float Stamina, float MaxStamina)
{
	if (StaminaText)
	{
		const FString String = FString::Printf(TEXT("%d"), Stamina);
		const FText Text = FText::FromString(String);
		StaminaText->SetText(Text);
	}
	if (MaxStaminaText)
	{
		const FString String = FString::Printf(TEXT("%d"), MaxStamina);
		const FText Text = FText::FromString(String);
		MaxStaminaText->SetText(Text);
	}
}

void USlashOverlay::SetGold(int32 Gold)
{
	if (GoldText && GoldTextStatus)
	{
		const FString String = FString::Printf(TEXT("%d"), Gold);
		const FText Text = FText::FromString(String);
		GoldText->SetText(Text);
		GoldTextStatus->SetText(Text);
	}
}

void USlashOverlay::SetSoul(int32 Soul)
{
	if (SoulText && SoulTextStatus)
	{
		const FString String = FString::Printf(TEXT("%d"), Soul);
		const FText Text = FText::FromString(String);
		SoulText->SetText(Text);
		SoulTextStatus->SetText(Text);
	}
}

void USlashOverlay::SetLevelUI(int32 Level, int32 RequiredSoul, int32 RequiredGold)
{
	if (LevelText && LevelTextStatus)
	{
		const FString String = FString::Printf(TEXT("%d"), Level);
		const FText Text = FText::FromString(String);
		LevelText->SetText(Text);
		LevelTextStatus->SetText(Text);
	}
	if (RequiredSoulText)
	{
		const FString String = FString::Printf(TEXT("%d"), RequiredSoul);
		const FText Text = FText::FromString(String);
		RequiredSoulText->SetText(Text);
	}
	if (RequiredGoldText)
	{
		const FString String = FString::Printf(TEXT("%d"), RequiredGold);
		const FText Text = FText::FromString(String);
		RequiredGoldText->SetText(Text);
	}
}

void USlashOverlay::SetStaminaRegenText(float StaminaRegenRate)
{
	if (StaminaRegenTextStatus)
	{
		// Tampilkan dua digit di belakang koma, bisa juga dibulatkan ke int jika kamu mau
		const FString RegenString = FString::Printf(TEXT("%.2f / Secon"), StaminaRegenRate);
		StaminaRegenTextStatus->SetText(FText::FromString(RegenString));
	}
}

void USlashOverlay::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (PopUpStatusAndLevelUP)
	{
		PopUpStatusAndLevelUP->SetVisibility(ESlateVisibility::Hidden);
	}

	if (PopUpSKill)
	{
		PopUpSKill->SetVisibility(ESlateVisibility::Hidden);
	}

	if (ButtonUpLevel)
	{
		ButtonUpLevel->OnClicked.AddDynamic(this, &USlashOverlay::OnUpgradeButtonClicked);
	}

	if (Button_CloseStatus)
	{
		Button_CloseStatus->OnClicked.AddDynamic(this, &USlashOverlay::OnCloseStatusClicked);
	}

	if (ASlashCharacter* Character = Cast<ASlashCharacter>(GetOwningPlayerPawn()))
	{
		if (UAttributeComponent* AttrComp = Character->GetAttributeComponent())
		{
			BindToAttributeComponent(AttrComp);
			UpdateSkillUI();
		}
	}

	if (DialogueContainer) DialogueContainer->SetVisibility(ESlateVisibility::Hidden); // Sembunyikan default
	if (NextLineButton) NextLineButton->OnClicked.AddDynamic(this, &USlashOverlay::OnNextLineButtonClicked);

	if (ChoicesContainer) ChoicesContainer->SetVisibility(ESlateVisibility::Hidden); // Sembunyikan default

	if (ButtonChoise_1 && TextChoise_1) { // Perbarui nama variabel
		ChoiceButtons.Add(ButtonChoise_1);
		ChoiceTexts.Add(TextChoise_1);
		ButtonChoise_1->OnClicked.AddDynamic(this, &USlashOverlay::OnChoiceButton_1_Clicked);
		ButtonChoise_1->SetVisibility(ESlateVisibility::Hidden); // Sembunyikan default
	}
	if (ButtonChoise_2 && TextChoise_2) { // Perbarui nama variabel
		ChoiceButtons.Add(ButtonChoise_2);
		ChoiceTexts.Add(TextChoise_2);
		ButtonChoise_2->OnClicked.AddDynamic(this, &USlashOverlay::OnChoiceButton_2_Clicked);
		ButtonChoise_2->SetVisibility(ESlateVisibility::Hidden);
	}
	if (ButtonChoise_3 && TextChoise_3) { // Perbarui nama variabel
		ChoiceButtons.Add(ButtonChoise_3);
		ChoiceTexts.Add(TextChoise_3);
		ButtonChoise_3->OnClicked.AddDynamic(this, &USlashOverlay::OnChoiceButton_3_Clicked);
		ButtonChoise_3->SetVisibility(ESlateVisibility::Hidden);
	}
	if (ButtonChoise_4 && TextChoise_4) { // Tambahkan init untuk tombol ke-4
		ChoiceButtons.Add(ButtonChoise_4);
		ChoiceTexts.Add(TextChoise_4);
		ButtonChoise_4->OnClicked.AddDynamic(this, &USlashOverlay::OnChoiceButton_4_Clicked); // Bind handler ke-4
		ButtonChoise_4->SetVisibility(ESlateVisibility::Hidden);
	}
	if (TextGame_Saved)
	{
		TextGame_Saved->SetVisibility(ESlateVisibility::Hidden);
	}
}

void USlashOverlay::NativeConstruct()
{
	Super::NativeConstruct();

	bIsUIConstructed = true;
}

void USlashOverlay::UpdateSkillUI()
{
	if (!AttributeComponent)
	{
		return;
	}

	// Cek dan log TextBlock
	if (!TB_Value_SkillPoin)
	{
		return;
	}

	// Ambil skill point dari AttributeComponent
	int32 SkillPoints = AttributeComponent->GetSkillPoints();

	// Gunakan fungsi SetSkillPoint yang sudah kamu buat
	SetSkillPoint(SkillPoints);

	for (auto SkillType : TEnumRange<ESkillType>())
	{
		const FSkillData* Skill = AttributeComponent->GetSkillData(SkillType);
		if (!Skill) continue;

		int32 Level = Skill->Level;
		float Damage = Skill->DamageLevels.IsValidIndex(Level - 1) ? Skill->DamageLevels[Level - 1] : 0.f;
		float Heal = Skill->HealPercentLevels.IsValidIndex(Level - 1) ? Skill->HealPercentLevels[Level - 1] : 0.f;
		float Duration = Skill->DurationLevels.IsValidIndex(Level - 1) ? Skill->DurationLevels[Level - 1] : 0.f;
		float Cooldown = Skill->CooldownLevels.IsValidIndex(Level - 1) ? Skill->CooldownLevels[Level - 1] : 0.f;

		FString ButtonText = Level == 0 ? FString::Printf(TEXT("Unlock (%d SP)"), Skill->UnlockCost) : TEXT("UP Level");
		FText CostText = FText::AsNumber(Skill->GetUpgradeCost());

		switch (SkillType)
		{
		case ESkillType::Fireball:
		{
			if (TB_LevelSkill_FireBall_Value) TB_LevelSkill_FireBall_Value->SetText(FText::AsNumber(Level));
			if (TB_UPLevelCost_FireBall_Value) TB_UPLevelCost_FireBall_Value->SetText(CostText);

			if (TB_Description_FireBall_Value)
			{
				if (Level == 0)
				{
					TB_Description_FireBall_Value->SetText(FText::FromString(TEXT(
						"The Fireball spell is a \n"
						"straight moving projectile magic\n"
						"that causes damage to only one \n"
						"focused target. The damage \n"
						"caused is (75) and has a \n"
						"cooldown of 5 seconds."
					)));
				}
				else
				{
					TB_Description_FireBall_Value->SetText(FText::FromString(
						FString::Printf(TEXT("The Fireball spell is a \nstraight moving projectile magic\nthat causes damage to only one \nfocused target. The damage \ncaused is %.0f and has a \ncooldown of %.0f seconds."), Damage, Cooldown)));
				}
			}

			if (TB_BTN_FireBall) TB_BTN_FireBall->SetText(FText::FromString(ButtonText));
			break;
		}
		case ESkillType::Zap:
		{
			if (TB_LevelSkill_Zap_Value) TB_LevelSkill_Zap_Value->SetText(FText::AsNumber(Level));
			if (TB_UPLevelCost_Zap_Value) TB_UPLevelCost_Zap_Value->SetText(CostText);

			if (TB_Description_Zap_Value)
			{
				if (Level == 0)
				{
					TB_Description_Zap_Value->SetText(FText::FromString(TEXT(
						"The Zap spell is a magic \n"
						"that causes area damage \n"
						"to the target it is focused on. \n"
						"The damage caused is (150) and \n"
						"has a cooldown of 20 seconds."
					)));
				}
				else
				{
					TB_Description_Zap_Value->SetText(FText::FromString(
						FString::Printf(TEXT("The Zap spell is a magic \nthat causes area damage \nto the target it is focused on. \nThe damage caused is %.0f and \nhas a cooldown of %.0f seconds."), Damage, Cooldown)));
				}
			}

			if (TB_BTN_Zap) TB_BTN_Zap->SetText(FText::FromString(ButtonText));
			break;
		}
		case ESkillType::Heal:
		{
			if (TB_LevelSkill_Heal_Value) TB_LevelSkill_Heal_Value->SetText(FText::AsNumber(Level));
			if (TB_UPLevelCost_Heal_Value) TB_UPLevelCost_Heal_Value->SetText(CostText);

			if (TB_Description_Heal_Value)
			{
				if (Level == 0)
				{
					TB_Description_Heal_Value->SetText(FText::FromString(TEXT(
						"The Heal spell is a healing magic, \n"
						"which will heal (5%%) of the \n"
						"player's maximum health and has a \n"
						"cooldown of 7 seconds."
					)));
				}
				else
				{
					TB_Description_Heal_Value->SetText(FText::FromString(
						FString::Printf(TEXT("The Heal spell is a healing magic, \nwhich will heal %.0f%% of the \nplayer's maximum health and has a \ncooldown of %.0f seconds."), Heal, Cooldown)));
				}
			}

			if (TB_BTN_Heal) TB_BTN_Heal->SetText(FText::FromString(ButtonText));
			break;
		}
		case ESkillType::StopTrap:
		{
			if (TB_LevelSkill_StopTrap_Value) TB_LevelSkill_StopTrap_Value->SetText(FText::AsNumber(Level));
			if (TB_UPLevelCost_StopTrap_Value) TB_UPLevelCost_StopTrap_Value->SetText(CostText);

			if (TB_Description_StopTrap_Value)
			{
				if (Level == 0)
				{
					TB_Description_StopTrap_Value->SetText(FText::FromString(TEXT(
						"The Stop Trap spell is a magic \n"
						"that will stop the movement \n"
						"of the trap for (10 seconds) and \n"
						"has a cooldown of 30 seconds."
					)));
				}
				else
				{
					TB_Description_StopTrap_Value->SetText(FText::FromString(
						FString::Printf(TEXT("The Stop Trap spell is a magic \nthat will stop the movement \nof the trap for (%.0f seconds) and \nhas a cooldown of %.0f seconds."), Duration, Cooldown)));
				}
			}

			if (TB_BTN_StopTrap) TB_BTN_StopTrap->SetText(FText::FromString(ButtonText));
			break;
		}
		}
	}
}

void USlashOverlay::OnDialogueAdvance(const FDialogueLine& CurrentLine)
{
	if (DialogueContainer) DialogueContainer->SetVisibility(ESlateVisibility::Visible);
	if (SpeakerNameText) SpeakerNameText->SetText(CurrentLine.SpeakerName);
	if (DialogueContentText) DialogueContentText->SetText(CurrentLine.DialogueText);

	// Sembunyikan semua tombol pilihan dan tampilkan NextLineButton untuk SimpleDialogue
	if (NextLineButton) NextLineButton->SetVisibility(ESlateVisibility::Visible); // Ini untuk SimpleDialogue
	if (ChoicesContainer) ChoicesContainer->SetVisibility(ESlateVisibility::Hidden); // Sembunyikan wadah pilihan

	// Sembunyikan setiap tombol pilihan secara eksplisit
	for (UButton* Button : ChoiceButtons) {
		if (Button) Button->SetVisibility(ESlateVisibility::Hidden);
	}

	if (ActiveDialogueComponent)
	{
		// Fungsi ini ada di SlashCharacter.cpp Anda, harusnya bisa diakses
		FDialogueSequence CurrentSeq = ActiveDialogueComponent->GetCurrentDialogueSequence();
		CurrentSequenceID = CurrentSeq.SequenceID;

		// Debug Log biar tahu ID-nya benar
		UE_LOG(LogTemp, Warning, TEXT("Current Sequence ID: %s"), *CurrentSequenceID.ToString());
	}
}

void USlashOverlay::OnDialogueEnd()
{
	// 1. Sembunyikan UI Dialog
	if (DialogueContainer) DialogueContainer->SetVisibility(ESlateVisibility::Hidden);

	// 2. CEK ID SEQUENCE TERAKHIR
	// Pastikan string "Upgrade Weapon" SAMA PERSIS dengan Sequence ID di Data Table Anda
	if (CurrentSequenceID == FName("Upgrade Weapon"))
	{
		// Buka Menu Upgrade (Mouse Muncul, Input UI Only)
		ToggleWeaponUpgradeMenu(true);
	}
	else
	{
		// Jika dialog lain (misal "Leave" atau "Greeting" yang habis waktunya)
		// Kembalikan ke Game Mode & Sembunyikan Mouse
		if (APlayerController* PC = GetOwningPlayer())
		{
			// Cek safety: Jangan matikan mouse kalau ternyata menu upgrade sedang terbuka
			if (!WeaponUpgradeWidget || !WeaponUpgradeWidget->IsInViewport())
			{
				PC->SetShowMouseCursor(false);
				PC->SetInputMode(FInputModeGameOnly());
			}
		}
	}

	// Reset ID biar aman
	CurrentSequenceID = NAME_None;
}

void USlashOverlay::OnDialogueChoiceRequired(const TArray<FDialogueChoice>& Choices)
{
	// <<< LOG KRUSIAL DI SINI
	UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: OnDialogueChoiceRequired CALLED. Number of choices: %d"), Choices.Num());
	// >>>

	if (ChoicesContainer)
	{
		ChoicesContainer->SetVisibility(ESlateVisibility::Visible);
		UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: ChoicesContainer visibility set to Visible."));
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("SlashOverlay: ChoicesContainer is NULL!")); // <<< ERROR JIKA TIDAK TERBIND
	}

	if (NextLineButton)
	{
		NextLineButton->SetVisibility(ESlateVisibility::Hidden);
		UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: NextLineButton visibility set to Hidden."));
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("SlashOverlay: NextLineButton is NULL!"));
	}

	for (int32 i = 0; i < ChoiceButtons.Num(); ++i)
	{
		if (ChoiceButtons[i] && ChoiceTexts[i])
		{
			if (Choices.IsValidIndex(i))
			{
				ChoiceButtons[i]->SetVisibility(ESlateVisibility::Visible);
				ChoiceTexts[i]->SetText(Choices[i].ChoiceText);
				UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Choice button %d visible. Text: %s"), i + 1, *Choices[i].ChoiceText.ToString());
			}
			else
			{
				ChoiceButtons[i]->SetVisibility(ESlateVisibility::Hidden);
				UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Choice button %d hidden (no corresponding choice data)."), i + 1);
			}
		}
		else {
			UE_LOG(LogTemp, Error, TEXT("SlashOverlay: ChoiceButton_%d or TextChoise_%d is NULL!"), i + 1, i + 1); // <<< ERROR JIKA TIDAK TERBIND
		}
	}
}

void USlashOverlay::OnDialogueOfferQuest(FName QuestID)
{
	// Logika ini dipicu saat NPC menawarkan quest
	ASlashCharacter* Player = Cast<ASlashCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (Player && Player->GetQuestComponent())
	{
		// ASUMSI: Data quest (FQuestData) sudah tersedia di suatu tempat (misalnya, di Data Table atau TMap di GameMode)
		// Untuk sekarang, kita akan menggunakan placeholder. Anda bisa memuat FQuestData dari sini
		// atau menyimpannya di Blueprint NPC jika QuestID cukup untuk menemukannya.

		// Placeholder untuk mendapatkan FQuestData dari QuestID
		FQuestData QuestToOffer;
		// ... Logika untuk mengambil data quest dari data table/game mode berdasarkan QuestID ...

		// Contoh membuat data quest sederhana secara manual
		if (QuestID == "MQ_InvestigateAridDesert")
		{
			QuestToOffer.QuestID = QuestID;
			QuestToOffer.QuestName = FText::FromString("Investigate the Arid Desert");
			QuestToOffer.bIsMainQuest = true;
			FQuestObjectiveData Objective1;
			Objective1.Description = FText::FromString("Find the ancient ruins.");
			Objective1.Type = EQuestObjectiveType::GoToLocation;
			Objective1.RequiredCount = 1;
			QuestToOffer.Objectives.Add(Objective1);
		}
		else // Jika tidak ada data quest yang cocok, jangan start
		{
			UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: No matching FQuestData found for QuestID: %s"), *QuestID.ToString());
			return;
		}

		// Coba mulai quest
		bool bQuestStarted = Player->GetQuestComponent()->StartQuest(QuestToOffer);

		if (bQuestStarted)
		{
			UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Quest '%s' offered and accepted!"), *QuestID.ToString());
			// NPC bisa memicu StartDialogue() dengan sequence "QuestAcceptedDialogue"
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Quest '%s' offered but NOT accepted (already active/completed or prereqs not met)."), *QuestID.ToString());
			// NPC bisa memicu StartDialogue() dengan sequence "QuestRejectedDialogue"
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("SlashOverlay: Player or Player's QuestComponent is NULL for OnDialogueOfferQuest."));
	}
}

void USlashOverlay::OnDialogueAttemptQuestCompletion(FName QuestID)
{
	ASlashCharacter* Player = Cast<ASlashCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (Player && Player->GetQuestComponent())
	{
		bool bQuestCompleted = Player->GetQuestComponent()->TryCompleteQuest(QuestID);

		if (bQuestCompleted)
		{
			UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Quest '%s' completed and rewards granted!"), *QuestID.ToString());
			// NPC bisa memicu StartDialogue() dengan sequence "QuestCompletedDialogue"
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Quest '%s' could NOT be completed (objectives not met)."), *QuestID.ToString());
			// NPC bisa memicu StartDialogue() dengan sequence "QuestNotReadyDialogue"
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("SlashOverlay: Player or Player's QuestComponent is NULL for OnDialogueAttemptQuestCompletion."));
	}
}

void USlashOverlay::UpdateQuestUI()
{
	if (!ActiveQuestComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: UpdateQuestUI called but ActiveQuestComponent is NULL. Clearing UI."));
		if (TextMain_Quest) TextMain_Quest->SetText(FText());
		if (TextMain_Quest_Description) TextMain_Quest_Description->SetText(FText());
		if (TextSide_Quest) TextSide_Quest->SetText(FText());
		if (TextSide_Quest_Description) TextSide_Quest_Description->SetText(FText());
		if (MainQuestContainer) MainQuestContainer->SetVisibility(ESlateVisibility::Hidden); // Sembunyikan container
		if (SideQuestContainer) SideQuestContainer->SetVisibility(ESlateVisibility::Hidden); // Sembunyikan container
		return;
	}

	// --- Update Main Quest UI ---
	FQuestData MainQuest = ActiveQuestComponent->GetActiveMainQuest();
	if (MainQuest.QuestID != NAME_None) // Quest ID tidak kosong
	{
		if (TextMain_Quest) TextMain_Quest->SetText(MainQuest.QuestName); // Set judul

		FString MainQuestDesc = MainQuest.QuestDescription.ToString(); // Ambil deskripsi umum
		// Tambahkan deskripsi objektif jika ada dan quest aktif
		if (MainQuest.Objectives.Num() > 0 && MainQuest.Status == EQuestStatus::Active)
		{
			MainQuestDesc += TEXT("\n\nObjectives:");
			for (const FQuestObjectiveData& Objective : MainQuest.Objectives)
			{
				MainQuestDesc += FString::Printf(TEXT("\n- %s (%d/%d) %s"),
					*Objective.Description.ToString(),
					Objective.CurrentCount,
					Objective.RequiredCount,
					Objective.bIsCompleted ? TEXT("[COMPLETED]") : TEXT("")
				);
			}
		}
		else if (MainQuest.Status == EQuestStatus::Completed) // Jika quest sudah selesai
		{
			MainQuestDesc += TEXT("\n\n[Quest Completed]");
		}

		if (TextMain_Quest_Description) TextMain_Quest_Description->SetText(FText::FromString(MainQuestDesc));
		if (MainQuestContainer) MainQuestContainer->SetVisibility(ESlateVisibility::Visible); // Tampilkan container
	}
	else
	{
		if (TextMain_Quest) TextMain_Quest->SetText(FText::FromString("Main Quest: None Active")); // Default teks jika tidak ada MQ aktif
		if (TextMain_Quest_Description) TextMain_Quest_Description->SetText(FText());
		if (MainQuestContainer) MainQuestContainer->SetVisibility(ESlateVisibility::Hidden); // Sembunyikan jika tidak ada MQ aktif
	}

	// --- Update Side Quest UI ---
	TArray<FQuestData> SideQuests = ActiveQuestComponent->GetActiveSideQuests();
	if (SideQuests.Num() > 0)
	{
		if (TextSide_Quest) TextSide_Quest->SetText(FText::FromString("Side Quests:")); // Judul Side Quest

		FString SideQuestDesc;
		for (const FQuestData& SQ : SideQuests)
		{
			SideQuestDesc += FString::Printf(TEXT("\n- %s (%s)"),
				*SQ.QuestName.ToString(),
				(SQ.Status == EQuestStatus::Active ? TEXT("Active") : TEXT("Completed"))
			);
			if (SQ.Objectives.Num() > 0 && SQ.Status == EQuestStatus::Active)
			{
				for (const FQuestObjectiveData& Obj : SQ.Objectives)
				{
					SideQuestDesc += FString::Printf(TEXT("\n  - %s (%d/%d)"),
						*Obj.Description.ToString(),
						Obj.CurrentCount,
						Obj.RequiredCount
					);
				}
			}
		}
		if (TextSide_Quest_Description) TextSide_Quest_Description->SetText(FText::FromString(SideQuestDesc));
		if (SideQuestContainer) SideQuestContainer->SetVisibility(ESlateVisibility::Visible); // Tampilkan container
	}
	else
	{
		if (TextSide_Quest) TextSide_Quest->SetText(FText::FromString("Side Quest: None Active")); // Default teks jika tidak ada SQ aktif
		if (TextSide_Quest_Description) TextSide_Quest_Description->SetText(FText());
		if (SideQuestContainer) SideQuestContainer->SetVisibility(ESlateVisibility::Hidden); // Sembunyikan jika tidak ada SQ aktif
	}

	UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Quest UI Updated. Main Quest: %s, Side Quests Count: %d"),
		MainQuest.QuestID != NAME_None ? *MainQuest.QuestID.ToString() : TEXT("None"),
		SideQuests.Num());
}

void USlashOverlay::OnQuestStatusChanged_Update(FQuestData Quest)
{
	UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Quest Status Changed Callback for Quest ID: %s"), *Quest.QuestID.ToString());
	UpdateQuestUI();
}

void USlashOverlay::OnObjectiveProgress_Update(FName QuestID, FName ObjectiveID)
{
	UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Objective Progress Callback for Quest ID: %s, Objective ID: %s"), *QuestID.ToString(), *ObjectiveID.ToString());
	UpdateQuestUI();
}

void USlashOverlay::OnActiveQuestsUpdated_Update()
{
	UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Active Quests List Updated Callback."));
	UpdateQuestUI();
}

void USlashOverlay::ToggleQuestPanelVisibility()
{
	if (!QuestRootPanel) // Gunakan QuestRootPanel sebagai pengontrol utama
	{
		UE_LOG(LogTemp, Error, TEXT("SlashOverlay: QuestRootPanel is NULL! Cannot toggle visibility."));
		return;
	}

	bool bIsVisible = QuestRootPanel->GetVisibility() == ESlateVisibility::Visible; // Dapatkan visibilitas QuestRootPanel

	// Toggle visibilitas QuestRootPanel
	QuestRootPanel->SetVisibility(bIsVisible ? ESlateVisibility::Hidden : ESlateVisibility::Visible);

	UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Quest Panel Visibility Toggled to %s"), bIsVisible ? TEXT("Hidden") : TEXT("Visible"));

	// --- Pengaturan Input Mode dan Kursor Mouse ---
	APlayerController* PC = GetOwningPlayer();
	if (PC)
	{
		if (!bIsVisible) // Jika akan menjadi Visible (membuka panel quest)
		{
			// Tetap di GameOnly agar pemain bisa bergerak, dan mouse TIDAK MUNCUL
			PC->bShowMouseCursor = false; // <<< JANGAN TAMPILKAN MOUSE
			PC->SetInputMode(FInputModeGameOnly()); // <<< TETAP GAMEONLY
			UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Quest Panel Visible. Input Mode: Game Only (No Mouse)."));
		}
		else // Jika akan menjadi Hidden (menutup panel quest)
		{
			PC->bShowMouseCursor = false; // Pastikan mouse hilang
			PC->SetInputMode(FInputModeGameOnly()); // Pastikan kembali ke Game Only
			UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Quest Panel Hidden. Input Mode: Game Only."));
		}
	}

	UpdateQuestUI();
}

void USlashOverlay::ToggleWeaponUpgradeMenu(bool bShow)
{
	if (bShow)
	{
		// 1. Buat Widget jika belum ada
		if (!WeaponUpgradeWidget && WeaponUpgradeWidgetClass)
		{
			WeaponUpgradeWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), WeaponUpgradeWidgetClass);
		}

		// 2. Tampilkan dan PAKSA Input Mode
		if (WeaponUpgradeWidget)
		{
			WeaponUpgradeWidget->AddToViewport();

			if (APlayerController* PC = GetOwningPlayer())
			{
				// A. Paksa Mouse Muncul
				PC->SetShowMouseCursor(true);

				// === [PERBAIKAN DI SINI] ===
				// Ganti 'FInputModeGameAndUI' menjadi 'FInputModeUIOnly'
				// Ini mencegah klik tembus ke game (karakter tidak akan menyerang saat klik menu)
				FInputModeUIOnly InputMode;

				InputMode.SetWidgetToFocus(WeaponUpgradeWidget->TakeWidget());
				InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

				PC->SetInputMode(InputMode);
				// ===========================
			}
		}
	}
	else
	{
		// Sembunyikan/Hapus
		if (WeaponUpgradeWidget)
		{
			WeaponUpgradeWidget->RemoveFromParent();

			// Kembalikan Input Mode ke Game
			if (APlayerController* PC = GetOwningPlayer())
			{
				PC->bShowMouseCursor = false;
				PC->SetInputMode(FInputModeGameOnly());
			}
		}
	}
}

void USlashOverlay::HideGameSavedNotification()
{
	if (TextGame_Saved)
	{
		TextGame_Saved->SetVisibility(ESlateVisibility::Hidden);
	}
}

void USlashOverlay::OnFireBallClicked()
{
	ASlashCharacter* Slash = Cast<ASlashCharacter>(GetOwningPlayerPawn());
	if (Slash && Slash->Attributes)
	{
		// === TAMBAHKAN LOG INI ===
		UE_LOG(LogTemp, Warning, TEXT("OnFireBallClicked: Slash Character and Attributes are valid."));

		const FSkillData* SkillData = Slash->Attributes->GetSkillData(ESkillType::Fireball);
		if (!SkillData)
		{
			UE_LOG(LogTemp, Error, TEXT("OnFireBallClicked: SkillData is NULL for Fireball!"));
			return;
		}

		bool bSuccess = false;
		if (SkillData->Level == 0)
		{
			bSuccess = Slash->Attributes->UnlockSkill(ESkillType::Fireball);
			if (bSuccess)
			{
				UE_LOG(LogTemp, Warning, TEXT("Fireball Unlocked!"));

				Slash->bHasSkillFireball = true;

				if (Slash->SkillUnlockSound)
				{
					UGameplayStatics::PlaySound2D(this, Slash->SkillUnlockSound);
				}
			}
			else {
				UE_LOG(LogTemp, Warning, TEXT("Failed to Unlock Fireball. Not enough SP or already unlocked. Current SP: %d, Unlock Cost: %d"), Slash->Attributes->GetSkillPoints(), SkillData->UnlockCost);
			}
		}
		else
		{
			bSuccess = Slash->Attributes->UpgradeSkill(ESkillType::Fireball);
			if (bSuccess)
			{
				UE_LOG(LogTemp, Warning, TEXT("Fireball Upgraded to Level %d!"), SkillData->Level); // Level sudah naik di dalam UpgradeSkill
				if (Slash->SkillUpgradeSound)
				{
					UGameplayStatics::PlaySound2D(this, Slash->SkillUpgradeSound);
				}
			}
			else {
				UE_LOG(LogTemp, Warning, TEXT("Failed to Upgrade Fireball. Not enough SP or max level reached. Current SP: %d, Upgrade Cost: %d"), Slash->Attributes->GetSkillPoints(), SkillData->GetUpgradeCost());
			}
		}

		if (bSuccess)
		{
			UpdateSkillUI();
		}
	}
	else
	{
		// === TAMBAHKAN LOG INI ===
		UE_LOG(LogTemp, Error, TEXT("OnFireBallClicked: Slash Character or Attributes is NULL!"));
	}
}

void USlashOverlay::OnZapClicked()
{
	ASlashCharacter* Slash = Cast<ASlashCharacter>(GetOwningPlayerPawn());
	if (Slash && Slash->Attributes)
	{
		// === TAMBAHKAN LOG INI ===
		UE_LOG(LogTemp, Warning, TEXT("OnFireBallClicked: Slash Character and Attributes are valid."));

		const FSkillData* SkillData = Slash->Attributes->GetSkillData(ESkillType::Zap);
		if (!SkillData)
		{
			UE_LOG(LogTemp, Error, TEXT("OnFireBallClicked: SkillData is NULL for Fireball!"));
			return;
		}

		bool bSuccess = false;
		if (SkillData->Level == 0)
		{
			bSuccess = Slash->Attributes->UnlockSkill(ESkillType::Zap);
			if (bSuccess)
			{
				UE_LOG(LogTemp, Warning, TEXT("Fireball Unlocked!"));

				Slash->bHasSkillZap = true;

				if (Slash->SkillUnlockSound)
				{
					UGameplayStatics::PlaySound2D(this, Slash->SkillUnlockSound);
				}
			}
			else {
				UE_LOG(LogTemp, Warning, TEXT("Failed to Unlock Fireball. Not enough SP or already unlocked. Current SP: %d, Unlock Cost: %d"), Slash->Attributes->GetSkillPoints(), SkillData->UnlockCost);
			}
		}
		else
		{
			bSuccess = Slash->Attributes->UpgradeSkill(ESkillType::Zap);
			if (bSuccess)
			{
				UE_LOG(LogTemp, Warning, TEXT("Fireball Upgraded to Level %d!"), SkillData->Level); // Level sudah naik di dalam UpgradeSkill
				if (Slash->SkillUpgradeSound)
				{
					UGameplayStatics::PlaySound2D(this, Slash->SkillUpgradeSound);
				}
			}
			else {
				UE_LOG(LogTemp, Warning, TEXT("Failed to Upgrade Fireball. Not enough SP or max level reached. Current SP: %d, Upgrade Cost: %d"), Slash->Attributes->GetSkillPoints(), SkillData->GetUpgradeCost());
			}
		}

		if (bSuccess)
		{
			UpdateSkillUI();
		}
	}
	else
	{
		// === TAMBAHKAN LOG INI ===
		UE_LOG(LogTemp, Error, TEXT("OnFireBallClicked: Slash Character or Attributes is NULL!"));
	}
}

void USlashOverlay::OnHealClicked()
{
	ASlashCharacter* Slash = Cast<ASlashCharacter>(GetOwningPlayerPawn());
	if (IsValid(Slash) && IsValid(Slash->Attributes))
	{
		UE_LOG(LogTemp, Warning, TEXT("OnHealClicked: Function entered!"));
		UE_LOG(LogTemp, Warning, TEXT("OnHealClicked: Slash Character and Attributes are valid."));

		const FSkillData* HealSkillData = Slash->Attributes->GetSkillData(ESkillType::Heal);
		if (!HealSkillData)
		{
			UE_LOG(LogTemp, Error, TEXT("OnHealClicked: SkillData is NULL for Heal!"));
			return;
		}

		bool bSuccess = false;
		if (HealSkillData->Level == 0) // Jika skill belum di-unlock
		{
			bSuccess = Slash->Attributes->UnlockSkill(ESkillType::Heal);
			if (bSuccess)
			{
				UE_LOG(LogTemp, Warning, TEXT("Heal Unlocked!"));

				Slash->bHasSkillHeal = true;

				if (Slash->SkillUnlockSound)
				{
					UGameplayStatics::PlaySound2D(this, Slash->SkillUnlockSound);
				}
			}
			else {
				UE_LOG(LogTemp, Warning, TEXT("Failed to Unlock Heal. Not enough SP or already unlocked. Current SP: %d, Unlock Cost: %d"), Slash->Attributes->GetSkillPoints(), HealSkillData->UnlockCost);
			}
		}
		else // Jika skill sudah di-unlock, maka tombol ini hanya untuk UP Level (bukan casting!)
		{
			bSuccess = Slash->Attributes->UpgradeSkill(ESkillType::Heal);
			if (bSuccess)
			{
				UE_LOG(LogTemp, Warning, TEXT("Heal Upgraded to Level %d!"), HealSkillData->Level);
				if (Slash->SkillUpgradeSound)
				{
					UGameplayStatics::PlaySound2D(this, Slash->SkillUpgradeSound);
				}
			}
			else {
				UE_LOG(LogTemp, Warning, TEXT("Failed to Upgrade Heal. Not enough SP or max level reached. Current SP: %d, Upgrade Cost: %d"), Slash->Attributes->GetSkillPoints(), HealSkillData->GetUpgradeCost());
			}
		}

		// Selalu update UI setelah interaksi UI (unlock/upgrade)
		UpdateSkillUI();
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("OnHealClicked: Slash Character or Attributes is NULL!"));
	}
}

void USlashOverlay::OnStopTrapClicked()
{
	ASlashCharacter* Slash = Cast<ASlashCharacter>(GetOwningPlayerPawn());
	if (Slash && Slash->Attributes)
	{
		// === TAMBAHKAN LOG INI ===
		UE_LOG(LogTemp, Warning, TEXT("OnFireBallClicked: Slash Character and Attributes are valid."));

		const FSkillData* SkillData = Slash->Attributes->GetSkillData(ESkillType::StopTrap);
		if (!SkillData)
		{
			UE_LOG(LogTemp, Error, TEXT("OnFireBallClicked: SkillData is NULL for Fireball!"));
			return;
		}

		bool bSuccess = false;
		if (SkillData->Level == 0)
		{
			bSuccess = Slash->Attributes->UnlockSkill(ESkillType::StopTrap);
			if (bSuccess)
			{
				UE_LOG(LogTemp, Warning, TEXT("Fireball Unlocked!"));

				Slash->bHasSkillTimeStop = true;

				if (Slash->SkillUnlockSound)
				{
					UGameplayStatics::PlaySound2D(this, Slash->SkillUnlockSound);
				}
			}
			else {
				UE_LOG(LogTemp, Warning, TEXT("Failed to Unlock Fireball. Not enough SP or already unlocked. Current SP: %d, Unlock Cost: %d"), Slash->Attributes->GetSkillPoints(), SkillData->UnlockCost);
			}
		}
		else
		{
			bSuccess = Slash->Attributes->UpgradeSkill(ESkillType::StopTrap);
			if (bSuccess)
			{
				UE_LOG(LogTemp, Warning, TEXT("Fireball Upgraded to Level %d!"), SkillData->Level); // Level sudah naik di dalam UpgradeSkill
				if (Slash->SkillUpgradeSound)
				{
					UGameplayStatics::PlaySound2D(this, Slash->SkillUpgradeSound);
				}
			}
			else {
				UE_LOG(LogTemp, Warning, TEXT("Failed to Upgrade Fireball. Not enough SP or max level reached. Current SP: %d, Upgrade Cost: %d"), Slash->Attributes->GetSkillPoints(), SkillData->GetUpgradeCost());
			}
		}

		if (bSuccess)
		{
			UpdateSkillUI();
		}
	}
	else
	{
		// === TAMBAHKAN LOG INI ===
		UE_LOG(LogTemp, Error, TEXT("OnFireBallClicked: Slash Character or Attributes is NULL!"));
	}
}

void USlashOverlay::OnUpgradeButtonClicked()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		ASlashCharacter* Character = Cast<ASlashCharacter>(PC->GetPawn());
		if (Character)
		{
			UAttributeComponent* Attr = Character->FindComponentByClass<UAttributeComponent>();
			if (Attr && Attr->CanLevelUp())
			{
				Attr->LevelUp();

				if (Character->LevelUpSound)
				{
					UGameplayStatics::PlaySound2D(Character, Character->LevelUpSound);
				}

				// Update Level UI
				SetLevelUI(
					Attr->GetLevel(),
					Attr->GetRequiredSoulsToLevelUp(),
					Attr->GetRequiredGoldToLevelUp()
				);

				// ?? Tambahkan ini:
				SetGold(Attr->GetGold());
				SetSoul(Attr->GetSouls());

				// ?? Tambahkan fungsi baru untuk update status lainnya:
				UpdateStatusUI(Attr);

				SetStaminaRegenText(Attr->GetStaminaRegen());
			}
		}
	}
}

void USlashOverlay::UpdateStatusUI(UAttributeComponent* Attr)
{
	if (!Attr) return;

	float CurrentHealth = Attr->GetHealth();
	float MaxHealth = Attr->GetMaxHealth();
	float CurrentStamina = Attr->GetStamina();
	float MaxStamina = Attr->GetMaxStamina();

	UE_LOG(LogTemp, Warning, TEXT("UpdateStatusUI: Health: %f / %f"), CurrentHealth, MaxHealth);
	UE_LOG(LogTemp, Warning, TEXT("UpdateStatusUI: Stamina: %f / %f"), CurrentStamina, MaxStamina);

	if (HealtText)
	{
		HealtText->SetText(FText::AsNumber(FMath::RoundToInt(CurrentHealth))); // Ini sudah benar
	}

	if (MaxHealtText)
	{
		MaxHealtText->SetText(FText::AsNumber(FMath::RoundToInt(MaxHealth))); // Ini sudah benar
	}

	if (StaminaText)
	{
		StaminaText->SetText(FText::AsNumber(FMath::RoundToInt(CurrentStamina)));
	}

	if (MaxStaminaText)
	{
		MaxStaminaText->SetText(FText::AsNumber(FMath::RoundToInt(MaxStamina)));
	}
	// Tambahkan juga update untuk Gold, Souls, Level, dll. jika UpdateStatusUI dipanggil untuk itu
	SetGold(Attr->GetGold());
	SetSoul(Attr->GetSouls());
	SetLevelUI(Attr->GetLevel(), Attr->GetRequiredSoulsToLevelUp(), Attr->GetRequiredGoldToLevelUp());
	SetStaminaRegenText(Attr->GetStaminaRegen());
}

void USlashOverlay::SetSkillPoint(int32 SkillPoints)
{
	if (TB_Value_SkillPoin)
	{
		const FString String = FString::Printf(TEXT("%d"), SkillPoints);
		const FText Text = FText::FromString(String);
		TB_Value_SkillPoin->SetText(Text);
	}
}

void USlashOverlay::BindToAttributeComponent(UAttributeComponent* InAttributeComponent)
{
	if (!InAttributeComponent) return;

	if (IsValid(AttributeComponent)) // Periksa apakah AttributeComponent lama masih valid
	{

	}

	AttributeComponent = InAttributeComponent;

	// Unbind dari komponen sebelumnya jika ada
	if (!AttributeComponent->OnSkillChanged.IsAlreadyBound(this, &USlashOverlay::UpdateSkillUI))
	{
		AttributeComponent->OnSkillChanged.AddDynamic(this, &USlashOverlay::UpdateSkillUI);
		UE_LOG(LogTemp, Warning, TEXT("OnSkillChanged bound successfully to UpdateSkillUI."));
	}
	else {
		UE_LOG(LogTemp, Warning, TEXT("OnSkillChanged already bound."));
	}

	UpdateSkillUI();

	if (IsValid(BTNFireBall) && !BTNFireBall->OnClicked.IsAlreadyBound(this, &USlashOverlay::OnFireBallClicked))
	{
		BTNFireBall->OnClicked.AddDynamic(this, &USlashOverlay::OnFireBallClicked);
		UE_LOG(LogTemp, Warning, TEXT("Fireball Button Bound!"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Fireball Button NOT Bound: BTNFireBall NULL or Already Bound."));
	}

	if (IsValid(BTNZap) && !BTNZap->OnClicked.IsAlreadyBound(this, &USlashOverlay::OnZapClicked))
	{
		BTNZap->OnClicked.AddDynamic(this, &USlashOverlay::OnZapClicked);
		UE_LOG(LogTemp, Warning, TEXT("Zap Button Bound!"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Zap Button NOT Bound: BTNZap NULL or Already Bound."));
	}

	if (IsValid(BTNHeal) && !BTNHeal->OnClicked.IsAlreadyBound(this, &USlashOverlay::OnHealClicked))
	{
		BTNHeal->OnClicked.AddDynamic(this, &USlashOverlay::OnHealClicked);
		UE_LOG(LogTemp, Warning, TEXT("Heal Button Bound!"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Heal Button NOT Bound: BTNHeal NULL or Already Bound."));
	}

	if (IsValid(BTNStopTrap) && !BTNStopTrap->OnClicked.IsAlreadyBound(this, &USlashOverlay::OnStopTrapClicked))
	{
		BTNStopTrap->OnClicked.AddDynamic(this, &USlashOverlay::OnStopTrapClicked);
		UE_LOG(LogTemp, Warning, TEXT("Trap Button Bound!"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Trap Button NOT Bound: BTNStopTrap NULL or Already Bound."));
	}
}

void USlashOverlay::BindToDialogueComponent(UDialogueComponent* InDialogueComponent)
{
	if (!InDialogueComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("SlashOverlay: BindToDialogueComponent received NULL InDialogueComponent."));
		return;
	}

	if (IsValid(ActiveDialogueComponent))
	{
		// Hapus binding lama jika ada
		ActiveDialogueComponent->OnDialogueNextLine.RemoveDynamic(this, &USlashOverlay::OnDialogueAdvance);
		ActiveDialogueComponent->OnDialogueEnded.RemoveDynamic(this, &USlashOverlay::OnDialogueEnd);
		ActiveDialogueComponent->OnChoiceRequired.RemoveDynamic(this, &USlashOverlay::OnDialogueChoiceRequired);
		ActiveDialogueComponent->OnDialogueQuestOffer.RemoveDynamic(this, &USlashOverlay::OnDialogueOfferQuest); // <<< Hapus binding lama
		ActiveDialogueComponent->OnDialogueQuestCompletionAttempt.RemoveDynamic(this, &USlashOverlay::OnDialogueAttemptQuestCompletion); // <<< Hapus binding lama
		UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Removed old DialogueComponent bindings."));
	}

	ActiveDialogueComponent = InDialogueComponent;

	// Tambahkan binding baru
	ActiveDialogueComponent->OnDialogueNextLine.AddDynamic(this, &USlashOverlay::OnDialogueAdvance);
	ActiveDialogueComponent->OnDialogueEnded.AddDynamic(this, &USlashOverlay::OnDialogueEnd);
	ActiveDialogueComponent->OnChoiceRequired.AddDynamic(this, &USlashOverlay::OnDialogueChoiceRequired);
	ActiveDialogueComponent->OnDialogueQuestOffer.AddDynamic(this, &USlashOverlay::OnDialogueOfferQuest); // <<< Binding baru
	ActiveDialogueComponent->OnDialogueQuestCompletionAttempt.AddDynamic(this, &USlashOverlay::OnDialogueAttemptQuestCompletion); // <<< Binding baru
	UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Bound new DialogueComponent delegates. OnChoiceRequired bound."));
}

void USlashOverlay::BindToQuestComponent(UQuestComponent* InQuestComponent)
{
	if (!InQuestComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("SlashOverlay: BindToQuestComponent received NULL InQuestComponent."));
		return;
	}

	if (IsValid(ActiveQuestComponent))
	{
		// Hapus binding lama jika ada
		ActiveQuestComponent->OnQuestStatusChanged.RemoveDynamic(this, &USlashOverlay::OnQuestStatusChanged_Update);
		ActiveQuestComponent->OnObjectiveProgress.RemoveDynamic(this, &USlashOverlay::OnObjectiveProgress_Update);
		ActiveQuestComponent->OnActiveQuestsUpdated.RemoveDynamic(this, &USlashOverlay::OnActiveQuestsUpdated_Update); // Perbarui nama fungsi
		UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Removed old QuestComponent bindings."));
	}

	ActiveQuestComponent = InQuestComponent;

	// Tambahkan binding baru
	ActiveQuestComponent->OnQuestStatusChanged.AddDynamic(this, &USlashOverlay::OnQuestStatusChanged_Update);
	ActiveQuestComponent->OnObjectiveProgress.AddDynamic(this, &USlashOverlay::OnObjectiveProgress_Update);
	ActiveQuestComponent->OnActiveQuestsUpdated.AddDynamic(this, &USlashOverlay::OnActiveQuestsUpdated_Update); // Perbarui nama fungsi

	UE_LOG(LogTemp, Warning, TEXT("SlashOverlay: Bound new QuestComponent delegates."));

	UpdateQuestUI(); // Update UI segera setelah binding
}

void USlashOverlay::ShowGameSavedNotification()
{
	if (TextInteraction) TextInteraction->SetVisibility(ESlateVisibility::Hidden);

	if (TextGame_Saved)
	{
		// 1. Munculkan Teks
		TextGame_Saved->SetVisibility(ESlateVisibility::Visible);

		// (Opsional) Putar suara 'ting' kecil jika mau
		// if (SaveSound) UGameplayStatics::PlaySound2D(this, SaveSound);

		// 2. Clear timer lama jika pemain spam tombol save (supaya durasi reset)
		if (GetWorld()->GetTimerManager().IsTimerActive(GameSavedTimer))
		{
			GetWorld()->GetTimerManager().ClearTimer(GameSavedTimer);
		}

		// 3. Set Timer untuk memanggil fungsi Hide setelah 3 detik
		GetWorld()->GetTimerManager().SetTimer(
			GameSavedTimer,
			this,
			&USlashOverlay::HideGameSavedNotification,
			3.0f, // Durasi tayang (3 detik)
			false
		);
	}
}

void USlashOverlay::SetInteractionPrompt(FString Message, bool bIsVisible)
{
	if (TextInteraction)
	{
		if (bIsVisible)
		{
			TextInteraction->SetText(FText::FromString(Message));
			TextInteraction->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			TextInteraction->SetVisibility(ESlateVisibility::Hidden);
		}
	}
}

void USlashOverlay::SetQuestText(FString Title, FString Description)
{
	// 1. Ubah Judul Quest (TextMain_Quest)
	if (TextMain_Quest)
	{
		TextMain_Quest->SetText(FText::FromString(Title));
	}

	// 2. Ubah Deskripsi (TextMain_Quest_Description)
	if (TextMain_Quest_Description)
	{
		TextMain_Quest_Description->SetText(FText::FromString(Description));
	}

	// 3. Pastikan Container Quest Terlihat (MainQuestContainer)
	// Sesuai file header Anda, variabelnya bernama MainQuestContainer
	if (MainQuestContainer)
	{
		MainQuestContainer->SetVisibility(ESlateVisibility::Visible);
	}
}


void USlashOverlay::OnCloseStatusClicked()
{
	// Ambil referensi ke Player Character
	if (APlayerController* PC = GetOwningPlayer())
	{
		ASlashCharacter* Character = Cast<ASlashCharacter>(PC->GetPawn());
		if (Character)
		{
			// Panggil fungsi TOGGLE di Character.
			// Karena menu sedang terbuka, fungsi ini otomatis akan:
			// 1. Menutup Menu
			// 2. Mengembalikan Input Game Only
			// 3. UNFREEZE Karakter (SetIgnoreMoveInput(false))
			Character->ToggleStatusPanel();
		}
	}
}

void USlashOverlay::OnNextLineButtonClicked()
{
	if (ActiveDialogueComponent)
	{
		ActiveDialogueComponent->AdvanceDialogue();
	}
}

void USlashOverlay::OnChoiceButton_1_Clicked()
{
	if (ActiveDialogueComponent)
	{
		ActiveDialogueComponent->MakeChoice(0);
		if (ChoicesContainer) ChoicesContainer->SetVisibility(ESlateVisibility::Hidden);
		for (UButton* Button : ChoiceButtons) { if (Button) Button->SetVisibility(ESlateVisibility::Hidden); }
	}
}

void USlashOverlay::OnChoiceButton_2_Clicked()
{
	if (ActiveDialogueComponent)
	{
		ActiveDialogueComponent->MakeChoice(1); // Pilihan kedua
		if (ChoicesContainer) ChoicesContainer->SetVisibility(ESlateVisibility::Hidden);
		for (UButton* Button : ChoiceButtons) { if (Button) Button->SetVisibility(ESlateVisibility::Hidden); }
	}
}

void USlashOverlay::OnChoiceButton_3_Clicked()
{
	if (ActiveDialogueComponent)
	{
		ActiveDialogueComponent->MakeChoice(2); // Pilihan ketiga
		if (ChoicesContainer) ChoicesContainer->SetVisibility(ESlateVisibility::Hidden);
		for (UButton* Button : ChoiceButtons) { if (Button) Button->SetVisibility(ESlateVisibility::Hidden); }
	}
}

void USlashOverlay::OnChoiceButton_4_Clicked()
{
	if (ActiveDialogueComponent)
	{
		ActiveDialogueComponent->MakeChoice(3); // Pilihan keempat
		if (ChoicesContainer) ChoicesContainer->SetVisibility(ESlateVisibility::Hidden);
		for (UButton* Button : ChoiceButtons) { if (Button) Button->SetVisibility(ESlateVisibility::Hidden); }
	}
}
