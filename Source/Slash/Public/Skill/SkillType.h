#pragma once
#pragma once

#include "CoreMinimal.h"
#include "SkillType.generated.h"

UENUM(BlueprintType)
enum class ESkillType : uint8
{
    Fireball     UMETA(DisplayName = "Fireball"),
    Zap          UMETA(DisplayName = "Zap"),
    Heal         UMETA(DisplayName = "Heal"),
    StopTrap     UMETA(DisplayName = "Stop Trap"),

    MAX          UMETA(Hidden)
};

ENUM_RANGE_BY_COUNT(ESkillType, ESkillType::MAX);