// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Item.h"
#include "EndGameItem.generated.h"

/**
 * 
 */
UCLASS()
class SLASH_API AEndGameItem : public AItem
{
	GENERATED_BODY()
	

public:
    // Fungsi untuk dijalankan saat Player menekan tombol interaksi (F/E)
    UFUNCTION(BlueprintCallable)
    void InteractWithItem();

protected:
    // Event untuk logika tamat di Blueprint (Sequence, UI Tamat, dll)
    UFUNCTION(BlueprintImplementableEvent)
    void EndGameSequence();
};
