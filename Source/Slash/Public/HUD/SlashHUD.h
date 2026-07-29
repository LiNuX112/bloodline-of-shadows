// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SlashHUD.generated.h"

class USlashOverlay;
class UUserWidget;

UCLASS()
class SLASH_API ASlashHUD : public AHUD
{
	GENERATED_BODY()
protected:
	virtual void BeginPlay() override;


private:
	UPROPERTY(EditDefaultsOnly, Category = Slash)
	TSubclassOf<class USlashOverlay> SlashOverlayClass;

	UPROPERTY()
	USlashOverlay* SlashOverlay;

	// 1. Tempat kita memilih WBP_GameOver di Editor
	UPROPERTY(EditDefaultsOnly, Category = "Slash|GameOver")
	TSubclassOf<UUserWidget> GameOverWidgetClass;

	// 2. Pointer untuk menyimpan widget setelah dibuat
	UPROPERTY()
	UUserWidget* GameOverWidget;

public:
	FORCEINLINE USlashOverlay* GetSlashOverlay() const { return SlashOverlay; }

	void ShowGameOverWidget();
};
