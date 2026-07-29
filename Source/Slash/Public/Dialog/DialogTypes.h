#pragma once

#include "CoreMinimal.h"
#include "DialogTypes.generated.h"

// Enum untuk jenis dialog (bisa diperluas nanti)
UENUM(BlueprintType)
enum class EDialogueType : uint8
{
    // Percakapan biasa, hanya melanjutkan ke baris berikutnya
    SimpleDialogue UMETA(DisplayName = "Simple Dialogue"),
    // Dialog dengan pilihan jawaban pemain (untuk masa depan)
    ChoiceDialogue UMETA(DisplayName = "Choice Dialogue"),
    // Dialog untuk menerima/menyelesaikan quest (untuk masa depan)
    QuestDialogue UMETA(DisplayName = "Quest Dialogue"),
    // Dialog untuk upgrade skill (untuk masa depan)
    SkillUpgradeDialogue UMETA(DisplayName = "Skill Upgrade Dialogue")
};

USTRUCT(BlueprintType)
struct FDialogueChoice
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue Choice")
    FText ChoiceText; // Teks yang akan ditampilkan pada tombol pilihan

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue Choice")
    FName NextSequenceID; // Sequence ID yang akan dilanjutkan jika pilihan ini dipilih

    // Opsional: Kondisi untuk menampilkan pilihan ini (misal: punya item tertentu, level tertentu)
    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue Choice")
    // bool bRequiresCondition;
    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue Choice", meta = (EditCondition = "bRequiresCondition"))
    // FName RequiredQuestID;
};

// Struktur untuk satu baris dialog
USTRUCT(BlueprintType)
struct FDialogueLine
{
    GENERATED_BODY()

    // <<< UBAH URUTAN: Type harus diinisialisasi sebelum DisplayDuration jika DisplayDuration tergantung pada Type
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
    EDialogueType Type;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (MultiLine = "true"))
    FText DialogueText;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
    FText SpeakerName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (EditCondition = "Type == EDialogueType::SimpleDialogue"))
    float DisplayDuration; // Deklarasikan setelah Type
    // >>>

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (EditCondition = "Type == EDialogueType::ChoiceDialogue"))
    TArray<FDialogueChoice> Choices;

    // ID Quest yang terkait dengan baris dialog ini
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Quest", meta = (EditCondition = "Type == EDialogueType::QuestDialogue"))
    FName QuestIDToAffect;

    // Apakah baris dialog ini menawarkan quest (jika QuestDialogue)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Quest", meta = (EditCondition = "Type == EDialogueType::QuestDialogue", ToolTip = "Jika ini baris QuestDialogue, apakah ini untuk Menawarkan Quest?"))
    bool bIsQuestOffer;

    // Apakah baris dialog ini untuk menyelesaikan/menyerahkan quest (jika QuestDialogue)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Quest", meta = (EditCondition = "Type == EDialogueType::QuestDialogue", ToolTip = "Jika ini baris QuestDialogue, apakah ini untuk Menyelesaikan Quest?"))
    bool bIsQuestCompletion;

    FDialogueLine() : Type(EDialogueType::SimpleDialogue), DisplayDuration(3.0f) {} // Pastikan urutan ini juga di konstruktor
};

// Struktur untuk seluruh urutan dialog (sebuah 'topik' dialog)
USTRUCT(BlueprintType)
struct FDialogueSequence
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
    FName SequenceID; // ID unik untuk urutan dialog ini (misal: "Kota_Warga1_Sapaan")

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
    TArray<FDialogueLine> DialogueLines; // Urutan baris dialog
};