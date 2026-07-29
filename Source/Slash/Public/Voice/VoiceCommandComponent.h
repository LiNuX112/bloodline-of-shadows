#pragma once
// Fill out your copyright notice in the Description page of Project Settings.
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AudioCapture.h"
#include "vosk_api.h"
#include "AudioCaptureComponent.h"
#include "VoiceCommandComponent.generated.h"

class ASlashCharacter;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class SLASH_API UVoiceCommandComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UVoiceCommandComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Fungsi ini akan mengembalikan daftar nama Microphone yang terdeteksi
	UFUNCTION(BlueprintCallable, Category = "Voice Settings")
	TArray<FString> GetAvailableMicrophones();

	// Fungsi untuk mendapatkan nama Mic yang sedang aktif (Default OS)
	UFUNCTION(BlueprintCallable, Category = "Voice Settings")
	FString GetCurrentMicrophoneName();

	UFUNCTION(BlueprintCallable, Category = "Voice Settings")
	int32 GetNumMicrophones();

	// Variabel untuk menyimpan level suara saat ini (0.0 sampai 1.0)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Voice Debug")
	float CurrentVoiceAmplitude;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Voice Debug")
	// [BARU] Simpan Index Mic saat ini (Default 0)
	int32 CurrentDeviceIndex = 0;

	// [OPTIMASI] Slider Sensitivity (Default 2.0 / 200%)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voice Settings")
	float MicSensitivity = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voice Settings")
	float VoiceSilenceThreshold = 0.05f;

	// [BARU] Variabel String untuk UI (Apa yang didengar Vosk)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Voice Debug")
	FString LastRecognizedText;

	// Fungsi helper untuk mengambil nilai tersebut (opsional, tapi rapi)
	UFUNCTION(BlueprintCallable, Category = "Voice Debug")
	float GetCurrentAmplitude();

	// [BARU] Fungsi ganti mic untuk dipanggil UI
	UFUNCTION(BlueprintCallable, Category = "Voice Settings")
	void ChangeInputDevice(int32 NewDeviceIndex);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY()
	ASlashCharacter* OwnerCharacter;

	Audio::FAudioCapture AudioCapture;
	VoskModel* Model;
	VoskRecognizer* Recognizer;
	FString PreviousPartialText;

	// --- TAMBAHAN BARU: BUFFER PENAMPUNG SUARA ---
	TArray<float> DebugAudioBuffer;
	// ---------------------------------------------

	void InitializeVoice();
	void OnAudioCapture(const float* InBuffer, int32 NumFrames, int32 NumChannels, int32 SampleRate, double StreamTime, bool bOverflow);
	void ProcessIntent(FString RawText);

	// --- TAMBAHAN BARU: FUNGSI SIMPAN WAV ---
	void SaveDebugWav();
	// ----------------------------------------

	FCriticalSection VoskMutex;

	// TAMBAHAN: Simpan info mic yang sebenarnya
	int32 RealSampleRate = 0;
	int32 RealNumChannels = 0;
	// [BARU] Menghitung durasi hening untuk reset otomatis
	float SilenceDuration = 0.0f;

	// [BARU] Ambang batas waktu untuk reset
	float ResetTimeThreshold = 1.0f;

	// [OPTIMASI 2] Deduplikasi partial result — hindari proses teks yang sama berkali-kali
	FString LastProcessedText = "";

	// [OPTIMASI 3] Frame skip — kirim ke Vosk setiap N buffer sekali
	int32 FrameSkipCounter = 0;
	int32 FrameSkipRate = 1; // Proses 1 dari setiap 2 buffer

	// [OPTIMASI 4] Pre-emphasis filter — simpan sample sebelumnya
	float PrevEmphSample = 0.0f;

	// Flag agar kita tidak init Vosk berkali-kali
	bool bVoskInitialized = false;

	// Fungsi helper untuk init Vosk nanti (saat data audio pertama masuk)
	void LazyInitVosk(int32 InSampleRate);

	// [BARU] Fungsi khusus untuk restart mic
	void StartMicrophoneCapture();

	// Timer untuk mengecek hardware
	FTimerHandle MicCheckTimer;

	// Menyimpan jumlah mic terakhir yang kita tahu
	int32 LastKnownMicCount = 0;

	// Fungsi yang akan dipanggil setiap 2 detik
	void CheckMicrophoneStatus();
};