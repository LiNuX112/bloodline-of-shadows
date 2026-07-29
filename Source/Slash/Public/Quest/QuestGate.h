// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Quest/QuestTypes.h"
#include "QuestGate.generated.h"

UCLASS()
class SLASH_API AQuestGate : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AQuestGate();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

    // Mesh Pintu
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    UStaticMeshComponent* GateMesh;

    // Quest ID yang dicek
    UPROPERTY(EditAnywhere, Category = "Quest Lock")
    FName RequiredQuestID;

    // Objektif ID yang harus selesai agar pintu terbuka
    UPROPERTY(EditAnywhere, Category = "Quest Lock")
    FName RequiredObjectiveID;

    // Apakah pintu sudah terbuka?
    bool bIsOpen = false;

    // Posisi target saat terbuka (misal turun ke bawah tanah)
    FVector TargetLocation;

    UPROPERTY(EditAnywhere, Category = "Quest Lock")
    FVector OpenOffset = FVector(0.f, 0.f, -400.f); // Geser ke bawah 400 unit
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
