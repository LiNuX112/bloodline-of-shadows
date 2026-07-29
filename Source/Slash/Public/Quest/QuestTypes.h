#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h" // Diperlukan jika menggunakan FName, FText di USTRUCT
#include "Engine/DataTable.h" // Diperlukan jika Anda ingin menggunakan Data Tables untuk quest
#include "QuestTypes.generated.h"

// --- Enum untuk Status Quest ---
UENUM(BlueprintType)
enum class EQuestStatus : uint8
{
    NotStarted UMETA(DisplayName = "Not Started"),
    Active UMETA(DisplayName = "Active"),
    Completed UMETA(DisplayName = "Completed"),
    Failed UMETA(DisplayName = "Failed") // Opsional, jika ada mekanik quest gagal
};

// --- Enum untuk Tipe Objektif Quest ---
UENUM(BlueprintType)
enum class EQuestObjectiveType : uint8
{
    // Objektif dasar
    KillEnemy UMETA(DisplayName = "Kill Enemy"), // Kalahkan musuh dengan tag tertentu
    CollectItem UMETA(DisplayName = "Collect Item"), // Kumpulkan item dengan tag/kelas tertentu
    GoToLocation UMETA(DisplayName = "Go To Location"), // Pergi ke lokasi tertentu
    TalkToNPC UMETA(DisplayName = "Talk To NPC"), // Berbicara dengan NPC

    // Objektif khusus untuk cerita Anda
    FindClue UMETA(DisplayName = "Find Clue"), // Temukan item/objek 'clue'
    ClearArea UMETA(DisplayName = "Clear Area"), // Kalahkan semua musuh di area

    // ... bisa diperluas ...
};

// --- Struktur Data untuk Reward Quest ---
USTRUCT(BlueprintType)
struct FQuestReward
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Reward")
    int32 GoldReward = 0; // Jumlah Gold yang diberikan

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Reward")
    int32 SoulsReward = 0; // Jumlah Souls yang diberikan

    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Reward")
    // TArray<TSubclassOf<AItem>> ItemRewards; // Item yang diberikan (jika ada)

    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Reward")
    // int32 SkillPointsReward = 0; // Skill Points yang diberikan
};

// --- Struktur Data untuk Satu Objektif Quest ---
USTRUCT(BlueprintType)
struct FQuestObjectiveData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective")
    FName ObjectiveID; // ID unik untuk objektif (misal: "KillGoblin_01")

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective")
    FText Description; // Deskripsi yang ditampilkan di UI (misal: "Kalahkan 5 Goblin di Distrik Pasar")

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective")
    EQuestObjectiveType Type; // Tipe objektif (KillEnemy, CollectItem, dll.)

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective", meta = (EditCondition = "Type == EQuestObjectiveType::KillEnemy || Type == EQuestObjectiveType::CollectItem || Type == EQuestObjectiveType::FindClue || Type == EQuestObjectiveType::ClearArea"))
    FName TargetTag; // Tag dari musuh/item/area yang relevan

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective", meta = (EditCondition = "Type == EQuestObjectiveType::GoToLocation"))
    FVector TargetLocation; // Lokasi tujuan jika GoToLocation

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective", meta = (EditCondition = "Type == EQuestObjectiveType::TalkToNPC"))
    FName NPCTag; // Tag NPC yang harus diajak bicara

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective")
    int32 RequiredCount = 1; // Jumlah yang dibutuhkan (misal: 5 musuh, 1 item)

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Objective")
    int32 CurrentCount = 0; // Jumlah yang sudah diselesaikan saat ini

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Objective")
    bool bIsCompleted = false; // Status penyelesaian objektif ini

    // Fungsi untuk memajukan progres objektif
    void Progress(int32 Amount = 1)
    {
        if (!bIsCompleted)
        {
            CurrentCount += Amount;
            if (CurrentCount >= RequiredCount)
            {
                bIsCompleted = true;
                CurrentCount = RequiredCount; // Pastikan tidak melebihi RequiredCount
            }
        }
    }
};

// --- Struktur Data untuk Keseluruhan Quest ---
USTRUCT(BlueprintType)
struct FQuestData : public FTableRowBase // Bisa diwarisi dari FTableRowBase jika pakai Data Table
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Info")
    FName QuestID; // ID unik untuk quest ini (misal: "MQ_ApiMasaLalu_Part1")

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Info")
    FText QuestName; // Nama quest (misal: "Api Masa Lalu: Pembersihan Kota")

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Info", meta = (MultiLine = "true"))
    FText QuestDescription; // Deskripsi umum quest

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Info")
    bool bIsMainQuest = false; // Apakah ini quest utama?

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Info", meta = (EditCondition = "!bIsMainQuest"))
    bool bRepeatable = false; // Apakah Side Quest ini bisa diulang? (Main Quest TIDAK bisa)

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest State")
    EQuestStatus Status = EQuestStatus::NotStarted; // Status quest saat ini

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Objectives")
    TArray<FQuestObjectiveData> Objectives; // Daftar objektif yang harus diselesaikan

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Rewards")
    FQuestReward Rewards; // Reward yang akan diterima saat quest selesai

    // Quest yang harus selesai sebelum ini bisa diambil (untuk chaining)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Prerequisites")
    TArray<FName> Prerequisites;

    // Quest yang akan di-unlock atau diberikan setelah ini selesai
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Next Steps")
    TArray<FName> UnlockedQuests;

    // NPC pemberi quest (untuk validasi atau tracking)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest NPCs")
    FName QuestGiverTag;
    // NPC penyelesai quest (jika berbeda dari pemberi)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest NPCs")
    FName QuestCompleterTag;

    bool operator==(const FQuestData& OtherQuest) const
    {
        return QuestID == OtherQuest.QuestID;
    }

    // Fungsi untuk menandai objektif sebagai selesai jika memenuhi kriteria
    void CheckObjectiveProgress(EQuestObjectiveType Type, FName TargetTag, int32 Amount = 1)
    {
        if (Status == EQuestStatus::Active)
        {
            for (FQuestObjectiveData& Objective : Objectives)
            {
                if (!Objective.bIsCompleted && Objective.Type == Type && (Objective.TargetTag == TargetTag || TargetTag == NAME_None))
                {
                    Objective.Progress(Amount);
                    // Jika ini adalah objektif "ClearArea" atau "GoToLocation"
                    if ((Type == EQuestObjectiveType::ClearArea || Type == EQuestObjectiveType::GoToLocation) && Objective.bIsCompleted)
                    {
                        // Tidak perlu jumlah, cukup set bIsCompleted = true
                    }
                    else if (Objective.bIsCompleted) // Untuk Kill, Collect, FindClue
                    {
                        // Sudah diselesaikan
                    }
                    return; // Hanya progress satu objektif per panggilan
                }
            }
        }
    }

    // Fungsi untuk memeriksa apakah semua objektif telah selesai
    bool AreAllObjectivesCompleted() const
    {
        for (const FQuestObjectiveData& Objective : Objectives)
        {
            if (!Objective.bIsCompleted)
            {
                return false;
            }
        }
        return true;
    }
};