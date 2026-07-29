// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/SlashHUD.h"
#include "Characters/SlashCharacter.h"
#include "HUD/SlashOverlay.h"
#include "Blueprint/UserWidget.h"

void ASlashHUD::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (World)
	{
		APlayerController* Controller = World->GetFirstPlayerController();
		if (Controller && SlashOverlayClass)
		{
			SlashOverlay = CreateWidget<USlashOverlay>(Controller, SlashOverlayClass);
			SlashOverlay->AddToViewport();
		}
	}
}

void ASlashHUD::ShowGameOverWidget()
{
    if (GameOverWidgetClass)
    {
        APlayerController* Controller = GetWorld()->GetFirstPlayerController();
        if (Controller)
        {
            // 1. Buat Widget
            GameOverWidget = CreateWidget<UUserWidget>(Controller, GameOverWidgetClass);

            if (GameOverWidget)
            {
                // 2. Tampilkan ke Layar
                GameOverWidget->AddToViewport();

                // 3. Sembunyikan Overlay HUD Utama (Health Bar dll) biar layar bersih
                if (SlashOverlay)
                {
                    SlashOverlay->SetVisibility(ESlateVisibility::Hidden);
                }

                // 4. Fokuskan Input ke UI & Munculkan Mouse
                FInputModeUIOnly InputModeData;
                InputModeData.SetWidgetToFocus(GameOverWidget->TakeWidget());
                InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

                Controller->SetInputMode(InputModeData);
                Controller->SetShowMouseCursor(true);
            }
        }
    }
}