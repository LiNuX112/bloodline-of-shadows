#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h" // Diperlukan untuk UENUM/USTRUCT
#include "GameDataTypes.generated.h" // HARUS PALING BAWAH

// Enums
UENUM(BlueprintType)
enum class E_DamageResponse : uint8
{
    None UMETA(DisplayName = "None"),
    HitReaction UMETA(DisplayName = "HitReaction"),
    Stagger UMETA(DisplayName = "Stagger"),
    Stun UMETA(DisplayName = "Stun"),
    KnockBack UMETA(DisplayName = "KnockBack")
};

UENUM(BlueprintType)
enum class E_DamageType : uint8
{
    None UMETA(DisplayName = "None"),
    Melee UMETA(DisplayName = "Melee"),
    Projectile UMETA(DisplayName = "Projectile"),
    Explosion UMETA(DisplayName = "Explosion"),
    Environment UMETA(DisplayName = "Environment")
};

// Struct S_DamageInfo
USTRUCT(BlueprintType)
struct FDamageInfo
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Info")
    float Amount;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Info")
    E_DamageType DamageType;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Info")
    E_DamageResponse DamageResponse;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Info")
    bool ShouldDamageInvisible;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Info")
    bool CanBeBlock;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Info")
    bool CanBeParried;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Info")
    bool ShouldForceInterrupt;

    // Default Constructor
    FDamageInfo()
        : Amount(0.f), DamageType(E_DamageType::None), DamageResponse(E_DamageResponse::None),
        ShouldDamageInvisible(false), CanBeBlock(false), CanBeParried(false), ShouldForceInterrupt(false)
    {
    }
};

UCLASS()
class UGameDataTypes : public UObject
{
    GENERATED_BODY()
};