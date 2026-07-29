// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Characters/BaseCharacter.h"
#include "Components/TextBlock.h" // <-- INCLUDE INI DIPINDAH KE ATAS
#include "Quest/QuestComponent.h" // <<< Pastikan ini di-include
#include "Quest/QuestTypes.h"
#include "Components/VerticalBox.h"
#include "SlashOverlay.generated.h" // HARUS PALING BAWAH SEBELUM UCLASS()

class UButton;
class ASlashCharacter;
class UAttributeComponent;
class UDialogueComponent;
class UVerticalBox;
class UQuestComponent;

/**
 * 
 */
UCLASS()
class SLASH_API USlashOverlay : public UUserWidget
{
	GENERATED_BODY()
public:

	void SetHealtBarPercent(float Percent);
	void SetStaminaBarPercent(float Percent);
	void SetHealtAndMaxHealt(float Healt, float MaxHealt);
	void StaminaAndMaxStamina(float Stamina, float MaxStamina);
	void SetGold(int32 Gold);
	void SetSoul(int32 Soul);
	void SetLevelUI(int32 Level, int32 RequiredSoul, int32 RequiredGold);
	void ToggleStatusPanel();
	bool IsStatusPanelVisible() const;
	void UpdateStatusUI(UAttributeComponent* Attr);
	void SetSkillPoint(int32 SkillPoints);
	void BindToAttributeComponent(UAttributeComponent* InAttributeComponent);
	void BindToDialogueComponent(UDialogueComponent* InDialogueComponent);
	void BindToQuestComponent(UQuestComponent* InQuestComponent);
	void ShowGameSavedNotification();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetInteractionPrompt(FString Message, bool bIsVisible);

	UFUNCTION(BlueprintCallable, Category = "Quest UI")
	void SetQuestText(FString Title, FString Description);
	
	UFUNCTION()
	void UpdateSkillUI();

	UFUNCTION()
	void OnDialogueAdvance(const FDialogueLine& CurrentLine);

	UFUNCTION()
	void OnDialogueEnd();

	UFUNCTION()
	void OnDialogueChoiceRequired(const TArray<FDialogueChoice>& Choices);

	UFUNCTION()
	void OnDialogueOfferQuest(FName QuestID); // Callback saat dialog menawarkan quest
	
	UFUNCTION()
	void OnDialogueAttemptQuestCompletion(FName QuestID); // Callback saat dialog mencoba menyelesaikan quest

	UFUNCTION()
	void UpdateQuestUI();

	UFUNCTION()
	void OnQuestStatusChanged_Update(FQuestData Quest); // Cocok dengan FOnQuestStatusChanged

	UFUNCTION()
	void OnObjectiveProgress_Update(FName QuestID, FName ObjectiveID); // Cocok dengan FOnObjectiveProgress

	UFUNCTION()
	void OnActiveQuestsUpdated_Update();

	UFUNCTION(BlueprintCallable, Category = "Quest UI") // Ini bisa dipanggil dari Blueprint karakter Anda (tombol J)
	void ToggleQuestPanelVisibility();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ToggleWeaponUpgradeMenu(bool bShow);

	UPROPERTY(meta = (BindWidget))
	class UCanvasPanel* PopUpStatusAndLevelUP;

	UPROPERTY(meta = (BindWidget))
	class UCanvasPanel* PopUpSKill;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* HealtText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* MaxHealtText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* StaminaText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* MaxStaminaText;

	UPROPERTY(meta = (BindWidget))
	class UCanvasPanel* DialogueContainer; // Panel yang menampung elemen dialog

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* SpeakerNameText; // TextBlock untuk nama pembicara

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* DialogueContentText; // TextBlock untuk isi dialog

	UPROPERTY(meta = (BindWidget))
	class UButton* NextLineButton;

	UPROPERTY(meta = (BindWidget))
	class UHorizontalBox* ChoicesContainer;

	UPROPERTY(meta = (BindWidget))
	UButton* ButtonChoise_1; // Nama sesuai UMG
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TextChoise_1; // Nama sesuai UMG

	UPROPERTY(meta = (BindWidget))
	UButton* ButtonChoise_2; // Nama sesuai UMG
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TextChoise_2; // Nama sesuai UMG

	UPROPERTY(meta = (BindWidget))
	UButton* ButtonChoise_3; // Nama sesuai UMG
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TextChoise_3; // Nama sesuai UMG

	UPROPERTY(meta = (BindWidget))
	UButton* ButtonChoise_4; // Tambahkan ini jika Anda punya 4 tombol di UMG
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TextChoise_4;

	UPROPERTY()
	TArray<UButton*> ChoiceButtons;
	UPROPERTY()
	TArray<UTextBlock*> ChoiceTexts;

	// Skill Points
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_Value_SkillPoin;

	// Descriptions
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_Description_FireBall_Value;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_Description_Zap_Value;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_Description_Heal_Value;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_Description_StopTrap_Value;

	// Skill Levels
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_LevelSkill_FireBall_Value;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_LevelSkill_Zap_Value;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_LevelSkill_Heal_Value;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_LevelSkill_StopTrap_Value;

	// Upgrade Costs
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_UPLevelCost_FireBall_Value;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_UPLevelCost_Zap_Value;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_UPLevelCost_Heal_Value;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_UPLevelCost_StopTrap_Value;

	// Buttons
	UPROPERTY(meta = (BindWidget))
	UButton* BTNFireBall;
	UPROPERTY(meta = (BindWidget))
	UButton* BTNZap;
	UPROPERTY(meta = (BindWidget))
	UButton* BTNHeal;
	UPROPERTY(meta = (BindWidget))
	UButton* BTNStopTrap;

	// Text di Button
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_BTN_FireBall;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_BTN_Zap;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_BTN_Heal;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TB_BTN_StopTrap;

	UFUNCTION(BlueprintCallable)
	void SetStaminaRegenText(float StaminaRegenRate);

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* StaminaRegenTextStatus;

	UPROPERTY()
	UAttributeComponent* AttributeComponent;

	UPROPERTY(meta = (BindWidget))
	class UCanvasPanel* QuestRootPanel;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* TextMain_Quest; // Judul Main Quest

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* TextMain_Quest_Description; // Deskripsi/Objektif Main Quest

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* TextSide_Quest; // Judul Side Quest (atau "Side Quests:")

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* TextSide_Quest_Description; // Deskripsi/Objektif Side Quest(s)

	UPROPERTY(meta = (BindWidget))
	class UVerticalBox* MainQuestContainer; // Asumsi ada container untuk Main Quest

	UPROPERTY(meta = (BindWidget))
	class UVerticalBox* SideQuestContainer;
protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	FName CurrentSequenceID;

	// Slot untuk memasukkan Blueprint Widget Upgrade (WBP_WeaponUpgrade)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI Classes")
	TSubclassOf<UUserWidget> WeaponUpgradeWidgetClass;

	// Instance widget yang sedang aktif
	UPROPERTY()
	UUserWidget* WeaponUpgradeWidget;

private:
	bool bIsUIConstructed = false;
	FTimerHandle GameSavedTimer;

	void HideGameSavedNotification();

	UFUNCTION()
	void OnFireBallClicked();

	UFUNCTION()
	void OnZapClicked();

	UFUNCTION()
	void OnHealClicked();

	UFUNCTION()
	void OnStopTrapClicked();

	UFUNCTION()
	void OnUpgradeButtonClicked();

	UFUNCTION()
	void OnCloseStatusClicked();

	UFUNCTION()
	void OnNextLineButtonClicked();

	UFUNCTION()
	void OnChoiceButton_1_Clicked(); // Perbarui nama ini jika Anda tidak ingin pakai OnChoiceButton_X

	UFUNCTION()
	void OnChoiceButton_2_Clicked();

	UFUNCTION()
	void OnChoiceButton_3_Clicked();

	UFUNCTION()
	void OnChoiceButton_4_Clicked();

	UPROPERTY(meta = (BindWidget))
	class UProgressBar* HealtProgressBar;

	UPROPERTY(meta = (BindWidget))
	class UProgressBar* StaminaProgressBar;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* GoldText;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* GoldTextStatus;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* SoulText;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* SoulTextStatus;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* LevelText;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* LevelTextStatus;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* RequiredSoulText;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* RequiredGoldText;

	UPROPERTY(meta = (BindWidget))
	class UButton* ButtonUpLevel;

	UPROPERTY(meta = (BindWidget))
	class UButton* Button_CloseStatus;

	UPROPERTY()
	UDialogueComponent* ActiveDialogueComponent;
	
	UPROPERTY()
	UQuestComponent* ActiveQuestComponent;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* TextGame_Saved;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* TextInteraction;
};
