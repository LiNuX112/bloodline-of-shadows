// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NPC/BaseNPC.h"
#include "SkillTrainerNPC.generated.h"

class UDialogueComponent;

/**
 * 
 */
UCLASS()
class SLASH_API ASkillTrainerNPC : public ABaseNPC
{
	GENERATED_BODY()
	
public:
	ASkillTrainerNPC();

protected:
	virtual void BeginPlay() override;


	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UDialogueComponent* DialogueComponent; // Referensi ke DialogueComponent NPC ini
	// Fungsi yang akan dipanggil ketika dialog tipe SkillUpgradeDialogue aktif dan pemain berinteraksi
	// Ini bisa dipicu dari DialogueComponent atau langsung dari Interact di Player
	UFUNCTION(BlueprintCallable, Category = "Skill Trainer")
	void OpenSkillUpgradeUIForPlayer(); // Fungsi untuk membuka UI skill

private:

};
