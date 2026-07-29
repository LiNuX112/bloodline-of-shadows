// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Blueprint/UserWidget.h"
#include "SlashGameInstance.generated.h"

/**
 * 
 */
UCLASS()
class SLASH_API USlashGameInstance : public UGameInstance
{
	GENERATED_BODY()
	
public:
	// Fungsi bawaan Unreal yang dipanggil saat GameInstance dibuat (awal game banget)
	virtual void Init() override;

	// Fungsi yang akan dipanggil otomatis saat map mulai loading
	UFUNCTION()
	void BeginLoadingScreen(const FString& MapName);

	// Variabel ini yang akan dicek oleh SlashCharacter nanti
	UPROPERTY(BlueprintReadWrite, Category = "SaveSystem")
	bool bShouldLoadSaveGame = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading Screen")
	TSubclassOf<UUserWidget> LoadingScreenWidgetClass;
};
