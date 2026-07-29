// Fill out your copyright notice in the Description page of Project Settings.


#include "Instance/SlashGameInstance.h"
#include "MoviePlayer.h" // Wajib ada untuk loading screen
#include "Blueprint/UserWidget.h"

void USlashGameInstance::Init()
{
	Super::Init();

	// Mendaftarkan fungsi kita ke Event "PreLoadMap"
	// Setiap kali map mau ganti, fungsi BeginLoadingScreen akan dipanggil
	FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &USlashGameInstance::BeginLoadingScreen);
}

void USlashGameInstance::BeginLoadingScreen(const FString& MapName)
{
    if (!IsRunningDedicatedServer())
    {
        if (GetMoviePlayer())
        {
            UE_LOG(LogTemp, Warning, TEXT("Loading Screen Started for map: %s"), *MapName);

            FLoadingScreenAttributes LoadingScreen;

            // Setting agar loading screen hilang otomatis saat loading selesai
            LoadingScreen.bAutoCompleteWhenLoadingCompletes = true;

            // Agar player tidak bisa skip loading (penting biar asset ke-load semua)
            LoadingScreen.bMoviesAreSkippable = false;
            LoadingScreen.bWaitForManualStop = false;

            // === BAGIAN UTAMA: GUNAKAN WIDGET ANDA ===
            if (LoadingScreenWidgetClass)
            {
                // Kita buat widgetnya secara instan
                UUserWidget* Widget = CreateWidget<UUserWidget>(this, LoadingScreenWidgetClass);

                // Ambil "isi dalam" widget (Slate Widget) untuk diserahkan ke MoviePlayer
                if (Widget)
                {
                    LoadingScreen.WidgetLoadingScreen = Widget->TakeWidget();
                }
            }
            else
            {
                // Fallback kalau lupa masukin WBP, pakai test widget biasa
                LoadingScreen.WidgetLoadingScreen = FLoadingScreenAttributes::NewTestLoadingScreenWidget();
            }
            // ==========================================

            GetMoviePlayer()->SetupLoadingScreen(LoadingScreen);
        }
    }
}

