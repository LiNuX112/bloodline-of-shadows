#pragma once

#include "CoreMinimal.h"
#include "BossTypes.generated.h"

UENUM(BlueprintType)
enum class EStateBos : uint8
{
	MBAIS_Idle UMETA(DisplayName = "Idle"),
	MBAIS_Chasing UMETA(DisplayName = "Chasing Player"),
	MBAIS_Repositioning UMETA(DisplayName = "Repositioning"),
	MBAIS_Wandering UMETA(DisplayName = "Wandering"),
	MBAIS_Attacking UMETA(DisplayName = "Attacking"),
	MBAIS_Pausing UMETA(DisplayName = "Pausing"),
	MBAIS_ChannelingAreaAttack UMETA(DisplayName = "ChannelingAreaAttack"),
	MBAIS_Dead UMETA(DisplayName = "Dead"),
	MBAIS_Intro UMETA(DisplayName = "Intro"), // <<--- TAMBAHKAN INI
	MBAIS_Resetting UMETA(DisplayName = "Resetting"), // <<--- TAMBAHKAN INI untuk reset
	MBAIS_Dormant UMETA(DisplayName = "Dormant") // <<--- TAMBAHKAN INI untuk sebelum aktif
};