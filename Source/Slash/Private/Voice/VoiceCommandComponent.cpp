// Fill out your copyright notice in the Description page of Project Settings.

#include "Voice/VoiceCommandComponent.h"
#include "Characters/SlashCharacter.h"
//#include "AudioMixerBlueprintLibrary.h"
#include "AudioCaptureCore.h"
#include "AudioCaptureDeviceInterface.h"
#include "Async/Async.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "AudioMixer.h"             // <--- WAJIB
#include "AudioMixerDevice.h"       // <--- WAJIB

UVoiceCommandComponent::UVoiceCommandComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	Model = nullptr;
	Recognizer = nullptr;
}

void UVoiceCommandComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ASlashCharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("VoiceComponent: Owner bukan ASlashCharacter!"));
	}

	// 1. Catat jumlah mic saat mulai
	LastKnownMicCount = GetNumMicrophones();

	// 2. Pasang Timer: Jalankan fungsi 'CheckMicrophoneStatus' setiap 2.0 detik (Looping)
	GetWorld()->GetTimerManager().SetTimer(MicCheckTimer, this, &UVoiceCommandComponent::CheckMicrophoneStatus, 2.0f, true);

	InitializeVoice();
}

void UVoiceCommandComponent::InitializeVoice()
{
	// 1. Load Model Vosk (Sama seperti sebelumnya)
	FString ModelPath = FPaths::ProjectContentDir() + "Models/vosk-model-small-en-us-0.15";

	if (!FPaths::DirectoryExists(ModelPath))
	{
		UE_LOG(LogTemp, Error, TEXT("VOSK ERROR: Folder Model TIDAK DITEMUKAN di: %s"), *ModelPath);
		return;
	}

	Model = vosk_model_new(TCHAR_TO_UTF8(*ModelPath));

	if (Model)
	{
		UE_LOG(LogTemp, Warning, TEXT("Vosk Model Loaded. Siap Start Mic..."));

		// 2. Panggil fungsi start mic kita yang baru
		CurrentDeviceIndex = 0; // Default awal
		StartMicrophoneCapture();
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Vosk Error: Gagal Load Model"));
	}
}

// 2. FUNGSI BARU: Lazy Init Vosk (Dipanggil otomatis)
void UVoiceCommandComponent::LazyInitVosk(int32 InSampleRate)
{
	if (bVoskInitialized) return;
	if (!Model) return;

	// Pastikan Sample Rate valid
	if (InSampleRate <= 0) InSampleRate = 44100; // Fallback

	const char* Grammar = "[\"fireball\", \"fire\", \"heal\", \"healing\", \"help\", \"zap\", \"lightning\", \"thunder\", \"trap\", \"stop\", \"time\", \"[unk]\"]";

	// --- DISINI KUNCINYA: Pakai Sample Rate asli dari Mic! ---
	Recognizer = vosk_recognizer_new_grm(Model, (float)InSampleRate, Grammar);

	RealSampleRate = InSampleRate; // Simpan untuk WAV header nanti
	bVoskInitialized = true;

	UE_LOG(LogTemp, Warning, TEXT("=== VOSK SIAP! Sample Rate Mic: %d Hz ==="), InSampleRate);
}

void UVoiceCommandComponent::OnAudioCapture(const float* InBuffer, int32 NumFrames, int32 NumChannels, int32 SampleRate, double StreamTime, bool bOverflow)
{
	// 1. Lazy Init Vosk (Sama seperti sebelumnya)
	if (!bVoskInitialized)
	{
		LazyInitVosk(SampleRate);
		return;
	}

	// 2. Hitung Amplitudo (Kekerasan Suara)
	float LocalMaxAmplitude = 0.0f;
	// Gunakan sensitivitas mic (minimal 1.0 biar gak 0)
	float EffectiveSensitivity = (MicSensitivity > 0.1f) ? MicSensitivity : 1.0f;

	for (int32 i = 0; i < NumFrames; i++)
	{
		// Ambil sample (biasanya channel 0)
		float RawSample = InBuffer[i * NumChannels];
		float AbsValue = FMath::Abs(RawSample * EffectiveSensitivity);
		if (AbsValue > LocalMaxAmplitude)
		{
			LocalMaxAmplitude = AbsValue;
		}
	}

	// 3. Update UI (Sama seperti sebelumnya)
	AsyncTask(ENamedThreads::GameThread, [this, LocalMaxAmplitude]()
		{
			if (LocalMaxAmplitude > CurrentVoiceAmplitude)
				CurrentVoiceAmplitude = LocalMaxAmplitude;
			else
				CurrentVoiceAmplitude = FMath::FInterpTo(CurrentVoiceAmplitude, LocalMaxAmplitude, 0.1f, 10.f);
		});

	// --- [LOGIKA BARU: INTELLIGENT NOISE GATE] ---

	// Hitung durasi buffer ini dalam detik (Frame / SampleRate)
	// Contoh: 512 frame / 44100 = 0.011 detik
	float BufferTime = (float)NumFrames / (float)SampleRate;

	// KASUS A: SUARA HENING (DI BAWAH THRESHOLD)
	if (LocalMaxAmplitude < VoiceSilenceThreshold)
	{
		// Tambahkan waktu hening
		SilenceDuration += BufferTime;

		// Jika sudah hening lebih dari 0.5 detik (ResetTimeThreshold)
		if (SilenceDuration > ResetTimeThreshold)
		{
			FScopeLock Lock(&VoskMutex);
			if (Recognizer)
			{
				// [KUNCI RAHASIA] 
				// Reset Vosk agar dia melupakan kata-kata sampah sebelumnya.
				// Ini membuat kata berikutnya ("Fireball") diproses FRESH & CEPAT.
				vosk_recognizer_reset(Recognizer);
			}
			// Reset timer supaya tidak spamming reset terus-menerus
			SilenceDuration = 0.0f;
		}

		// Hentikan proses di sini (Hemat CPU)
		return;
	}

	// KASUS B: ADA SUARA (DI ATAS THRESHOLD)
	// Reset timer hening karena ada suara masuk
	SilenceDuration = 0.0f;

	// --- [AKHIR LOGIKA BARU] ---

	// [OPTIMASI 3] FRAME SKIP
	// Kirim ke Vosk hanya setiap FrameSkipRate buffer sekali
	// Contoh FrameSkipRate=2: buffer ke-1 skip, ke-2 proses, ke-3 skip, dst.
	FrameSkipCounter++;
	if (FrameSkipCounter % FrameSkipRate != 0) return;


	// 4. Proses ke Vosk (Hanya jalan jika ada suara)
	FScopeLock Lock(&VoskMutex);
	if (!Recognizer) return;

	// Konversi float ke int16 (format yang dibutuhkan Vosk)
	// float: range -1.0 hingga 1.0 (format internal Unreal Engine)
	// int16: range -32768 hingga 32767 (format Vosk)
	int16* ShortBuffer = new int16[NumFrames];
	for (int32 i = 0; i < NumFrames; i++)
	{
		float CurrentSample = InBuffer[i * NumChannels] * EffectiveSensitivity;
		float Clamped = FMath::Clamp(CurrentSample, -1.0f, 1.0f);
		ShortBuffer[i] = (int16)(Clamped * 32767.0f);
	}

	// Kirim ke Vosk
	int AcceptResult = vosk_recognizer_accept_waveform_s(Recognizer, ShortBuffer, NumFrames);

	// Ambil Hasil (Partial atau Final)
	// Kita ambil Partial juga biar makin responsif
	const char* ResultJSON = nullptr;
	if (AcceptResult)
	{
		ResultJSON = vosk_recognizer_result(Recognizer); // Kalimat selesai
	}
	else
	{
		ResultJSON = vosk_recognizer_partial_result(Recognizer); // Masih ngomong
	}

	FString ParsedText = "";
	if (ResultJSON)
	{
		ParsedText = FString(UTF8_TO_TCHAR(ResultJSON));
	}

	// Bersihkan memori buffer
	delete[] ShortBuffer;

	// [OPTIMASI 2] DEDUPLIKASI PARTIAL RESULT
	// Hanya proses kalau teksnya BERBEDA dari sebelumnya
	// Mencegah ProcessIntent dipanggil berkali-kali untuk teks yang sama
	if (!ParsedText.IsEmpty() && ParsedText != LastProcessedText)
	{
		LastProcessedText = ParsedText;
		AsyncTask(ENamedThreads::GameThread, [this, ParsedText]()
			{
				ProcessIntent(ParsedText);
			});
	}
}

void UVoiceCommandComponent::ProcessIntent(FString RawText)
{
	// 1. Bersihkan JSON
	FString CleanText = RawText;
	CleanText = CleanText.Replace(TEXT("{"), TEXT("")).Replace(TEXT("}"), TEXT(""))
		.Replace(TEXT("\"text\""), TEXT("")).Replace(TEXT("\"partial\""), TEXT(""))
		.Replace(TEXT(":"), TEXT("")).Replace(TEXT("\""), TEXT(""));

	CleanText = CleanText.TrimStartAndEnd(); // Hapus spasi depan/belakang

	// 2. Filter JSON/Noise
	FString Command = RawText.ToLower(); // Kita cek dari RawText (JSON asli)

	// Jika hasil kosong, ATAU cuma noise pendek (kurang dari 3 huruf), ABAIKAN.
	// Filter ini penting biar UI gak kedap-kedip
	if (CleanText.IsEmpty() || CleanText.Len() < 3) return;

	// Jika JSON isinya kosong ("")
	if (Command.Contains(": \"\"")) return;

	// 3. [BARU] UPDATE UI DI SINI (Setelah lolos filter)
	// Jadi yang muncul di layar pasti kata yang valid
	LastRecognizedText = CleanText;

	// Log Debug
	UE_LOG(LogTemp, Warning, TEXT("Vosk Heard: %s"), *CleanText);

	if (!OwnerCharacter) return;

	bool bSkillTriggered = false;

	// 4. Logika Skill — Exact Word Match
	// Dicek pada CleanText (sudah bersih dari JSON markup seperti {"partial":"..."}).
	// HasExactWord memastikan kata berdiri sendiri — tidak trigger dari substring.
	// Batas kata yang diterima: spasi, tanda kutip, atau awal/akhir string.
	auto HasExactWord = [&](const FString& Haystack, const TArray<FString>& Keywords) -> bool
	{
		for (const FString& Keyword : Keywords)
		{
			int32 Pos = Haystack.Find(Keyword, ESearchCase::IgnoreCase);
			while (Pos != INDEX_NONE)
			{
				// Batas kiri: awal string, spasi, atau tanda kutip/tanda baca
				bool bLeftOk = (Pos == 0);
				if (!bLeftOk)
				{
					TCHAR LeftChar = Haystack[Pos - 1];
					bLeftOk = (LeftChar == ' ' || LeftChar == '"' || LeftChar == '\'' || LeftChar == ',');
				}

				// Batas kanan: akhir string, spasi, atau tanda kutip/tanda baca
				int32 EndPos  = Pos + Keyword.Len();
				bool bRightOk = (EndPos >= Haystack.Len());
				if (!bRightOk)
				{
					TCHAR RightChar = Haystack[EndPos];
					bRightOk = (RightChar == ' ' || RightChar == '"' || RightChar == '\'' || RightChar == ',');
				}

				if (bLeftOk && bRightOk) return true;

				Pos = Haystack.Find(Keyword, ESearchCase::IgnoreCase, ESearchDir::FromStart, EndPos);
			}
		}
		return false;
	};

	// Gunakan CleanText (sudah bersih dari JSON) bukan Command (masih raw JSON)
	// CleanText sudah di-TrimStartAndEnd di atas, kita ToLower dulu
	FString LowerClean = CleanText.ToLower();

	if (HasExactWord(LowerClean, { "heal", "healing" }))
	{
		OwnerCharacter->CastHealSkill();
		bSkillTriggered = true;
	}
	else if (HasExactWord(LowerClean, { "zap", "lightning", "thunder" }))
	{
		OwnerCharacter->CastZapSkill();
		bSkillTriggered = true;
	}
	else if (HasExactWord(LowerClean, { "trap", "stop" }))
	{
		OwnerCharacter->CastStopTrapSkill();
		bSkillTriggered = true;
	}
	else if (HasExactWord(LowerClean, { "fireball", "fire" }))
	{
		OwnerCharacter->CastFireballSkill();
		bSkillTriggered = true;
	}

	// Reset Vosk jika skill keluar
	if (bSkillTriggered)
	{
		// Feedback Visual Tambahan kalau sukses (Opsional)
		LastRecognizedText = CleanText.ToUpper() + " [CASTING!]";

		FScopeLock Lock(&VoskMutex);
		if (Recognizer)
		{
			vosk_recognizer_reset(Recognizer);
		}
	}
}

void UVoiceCommandComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SaveDebugWav();
	DebugAudioBuffer.Empty();

	if (AudioCapture.IsStreamOpen())
	{
		AudioCapture.StopStream();
		AudioCapture.CloseStream();
	}

	// --- BERSIHKAN MEMORI DENGAN GEMBOK ---
	{
		FScopeLock Lock(&VoskMutex); // Kunci dulu

		if (Recognizer)
		{
			vosk_recognizer_free(Recognizer);
			Recognizer = nullptr;
		}
		if (Model)
		{
			vosk_model_free(Model);
			Model = nullptr;
		}
	} // Kunci terbuka

	Super::EndPlay(EndPlayReason);
}

void UVoiceCommandComponent::SaveDebugWav()
{
	if (DebugAudioBuffer.Num() == 0) return;

	FString FilePath = FPaths::ProjectSavedDir() + "DebugRecording.wav";

	TArray<uint8> Blob;
	for (float Sample : DebugAudioBuffer)
	{
		int16 IntSample = (int16)FMath::Clamp(Sample * 32767.0f, -32768.0f, 32767.0f);
		Blob.Add(IntSample & 0xFF);
		Blob.Add((IntSample >> 8) & 0xFF);
	}

	// --- GUNAKAN SAMPLE RATE ASLI, JANGAN 48000 HARDCODE ---
	int32 SampleRate = (RealSampleRate > 0) ? RealSampleRate : 44100;
	int32 NumChannels = 1; // Kita selalu convert ke Mono di OnAudioCapture
	// -------------------------------------------------------

	int32 BitsPerSample = 16;
	int32 DataSize = Blob.Num();
	int32 FileSize = 36 + DataSize;

	TArray<uint8> WavHeader;
	WavHeader.AddUninitialized(44);

	FMemory::Memcpy(WavHeader.GetData(), "RIFF", 4);
	FMemory::Memcpy(WavHeader.GetData() + 4, &FileSize, 4);
	FMemory::Memcpy(WavHeader.GetData() + 8, "WAVE", 4);
	FMemory::Memcpy(WavHeader.GetData() + 12, "fmt ", 4);
	int32 Subchunk1Size = 16;
	FMemory::Memcpy(WavHeader.GetData() + 16, &Subchunk1Size, 4);
	int16 AudioFormat = 1;
	FMemory::Memcpy(WavHeader.GetData() + 20, &AudioFormat, 2);
	int16 NumChannels16 = (int16)NumChannels;
	FMemory::Memcpy(WavHeader.GetData() + 22, &NumChannels16, 2);

	// Sample Rate Dinamis
	FMemory::Memcpy(WavHeader.GetData() + 24, &SampleRate, 4);

	int32 ByteRate = SampleRate * NumChannels * BitsPerSample / 8;
	FMemory::Memcpy(WavHeader.GetData() + 28, &ByteRate, 4);
	int16 BlockAlign = (int16)(NumChannels * BitsPerSample / 8);
	FMemory::Memcpy(WavHeader.GetData() + 32, &BlockAlign, 2);
	int16 BitsPerSample16 = (int16)BitsPerSample;
	FMemory::Memcpy(WavHeader.GetData() + 34, &BitsPerSample16, 2);
	FMemory::Memcpy(WavHeader.GetData() + 36, "data", 4);
	FMemory::Memcpy(WavHeader.GetData() + 40, &DataSize, 4);

	WavHeader.Append(Blob);

	if (FFileHelper::SaveArrayToFile(WavHeader, *FilePath))
	{
		UE_LOG(LogTemp, Warning, TEXT("=== AUDIO TERSIMPAN: %s (Rate: %d) ==="), *FilePath, SampleRate);
	}
}

void UVoiceCommandComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

// --- PERBAIKAN 2: MATIKAN SEMENTARA FITUR LIST MIC ---
// Masalah: Error C3861 (GetAudioCaptureDeviceInfo not found) di UE 5.4
// Solusi: Return nilai dummy agar bisa compile. Fitur ini tidak merusak gameplay.

TArray<FString> UVoiceCommandComponent::GetAvailableMicrophones()
{
	TArray<FString> MicNames;

	// KODE LAMA (ERROR DI 5.4) KITA KOMENTARI DULU:
	/*
	Audio::FAudioCapture AudioCaptureImpl;
	TArray<Audio::FAudioCaptureDeviceInfo> Devices;
	int32 NumDevices = 0;

	if (AudioCaptureImpl.GetAudioCaptureDeviceInfo(Devices, NumDevices))
	{
		for (const Audio::FAudioCaptureDeviceInfo& Device : Devices)
		{
			MicNames.Add(Device.DeviceName.ToString());
		}
	}
	*/

	MicNames.Add(TEXT("Default System Mic (Index 0)"));
	MicNames.Add(TEXT("Second Input (Index 1)")); // Buat ngetes geser kanan
	MicNames.Add(TEXT("Third Input (Index 2)"));

	return MicNames;

}

FString UVoiceCommandComponent::GetCurrentMicrophoneName()
{
	// KODE LAMA (ERROR DI 5.4) KITA KOMENTARI DULU:
	/*
	Audio::FAudioCapture AudioCaptureImpl;
	TArray<Audio::FAudioCaptureDeviceInfo> Devices;
	int32 NumDevices = 0;

	if (AudioCaptureImpl.GetAudioCaptureDeviceInfo(Devices, NumDevices))
	{
		if (Devices.Num() > 0)
		{
			return Devices[0].DeviceName.ToString() + " (System Default)";
		}
	}
	*/

	return TEXT("Default Microphone (System)");
}

int32 UVoiceCommandComponent::GetNumMicrophones()
{
	return GetAvailableMicrophones().Num();
}

float UVoiceCommandComponent::GetCurrentAmplitude()
{
	// Kita buat agak smooth turunnya biar enak dilihat di UI (seperti VU Meter)
	return CurrentVoiceAmplitude;
}

void UVoiceCommandComponent::StartMicrophoneCapture()
{
	// 1. Matikan stream lama
	if (AudioCapture.IsStreamOpen())
	{
		AudioCapture.StopStream();
		AudioCapture.CloseStream();
	}

	// 2. Setup Callback
	Audio::FOnAudioCaptureFunction OnCapture = [this](const void* AudioData, int32 NumFrames, int32 NumChannels, int32 SampleRate, double StreamTime, bool bOverFlow)
		{
			const float* FloatData = static_cast<const float*>(AudioData);
			OnAudioCapture(FloatData, NumFrames, NumChannels, SampleRate, StreamTime, bOverFlow);
		};

	// 3. Setup Parameter (Gunakan Index kita)
	Audio::FAudioCaptureDeviceParams Params;
	Params.DeviceIndex = CurrentDeviceIndex;
	Params.NumInputChannels = 1;

	// 4. Coba Buka Stream
	// Kita naikkan buffer ke 2048 biar aman
	if (AudioCapture.OpenAudioCaptureStream(Params, OnCapture, 512))
	{
		AudioCapture.StartStream();
		UE_LOG(LogTemp, Warning, TEXT("Microphone Index %d: STARTED"), CurrentDeviceIndex);

		// Reset Vosk
		{
			FScopeLock Lock(&VoskMutex);
			bVoskInitialized = false;
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Microphone Index %d: GAGAL DIBUKA (Mungkin tidak ada)"), CurrentDeviceIndex);

		// Opsional: Kalau gagal, otomatis balik ke 0 (Default)
		if (CurrentDeviceIndex != 0)
		{
			// CurrentDeviceIndex = 0;
			// StartMicrophoneCapture(); // Coba lagi default
		}
	}
}

void UVoiceCommandComponent::CheckMicrophoneStatus()
{
	// Ambil jumlah mic saat ini (Realtime)
	int32 CurrentMicCount = GetNumMicrophones();

	// LOGIKA DETEKSI CABUT/COLOK:
	// Jika jumlah mic berubah (berkurang atau bertambah)
	if (CurrentMicCount != LastKnownMicCount)
	{
		UE_LOG(LogTemp, Warning, TEXT("HARDWARE CHANGE DETECTED! Old: %d, New: %d"), LastKnownMicCount, CurrentMicCount);

		// Jika mic berkurang (artinya ada yang dicabut)
		if (CurrentMicCount < LastKnownMicCount)
		{
			// Cek apakah Index kita saat ini masih valid?
			// Misal kita pake Index 1, tapi sekarang mic cuma ada 1 (Index 0 doang).
			if (CurrentDeviceIndex >= CurrentMicCount)
			{
				UE_LOG(LogTemp, Error, TEXT("Mic yang dipakai HILANG! Pindah ke Default (0)."));

				// PAKSA PINDAH KE DEFAULT (Mic Laptop/Internal)
				ChangeInputDevice(0);
			}
			else
			{
				// Kalau mic berkurang tapi index kita masih aman (misal kita pake 0, yang dicabut index 1)
				// Kita restart saja biar aman refresh stream-nya
				StartMicrophoneCapture();
			}
		}
		else
		{
			// Kalau mic bertambah (User colok mic baru)
			// Opsional: Mau otomatis pindah ke mic baru atau tetap?
			// Biasanya tetap saja, biarkan user milih manual.
			UE_LOG(LogTemp, Warning, TEXT("Mic Baru Terdeteksi."));
		}

		// Update data terakhir
		LastKnownMicCount = CurrentMicCount;
	}
}

void UVoiceCommandComponent::ChangeInputDevice(int32 NewDeviceIndex)
{
	if (NewDeviceIndex < 0) NewDeviceIndex = 0; // Safety

	UE_LOG(LogTemp, Warning, TEXT("Switching to Mic Index: %d"), NewDeviceIndex);

	CurrentDeviceIndex = NewDeviceIndex;
	StartMicrophoneCapture();
}