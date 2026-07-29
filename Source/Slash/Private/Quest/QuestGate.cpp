// Fill out your copyright notice in the Description page of Project Settings.


#include "Quest/QuestGate.h"
#include "Kismet/GameplayStatics.h"
#include "Characters/SlashCharacter.h"
#include "Quest/QuestComponent.h"


// Sets default values
AQuestGate::AQuestGate()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	GateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GateMesh"));
	RootComponent = GateMesh;
}

// Called when the game starts or when spawned
void AQuestGate::BeginPlay()
{
	Super::BeginPlay();
	TargetLocation = GetActorLocation() + OpenOffset;
}

// Called every frame
void AQuestGate::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

    // Jika sudah terbuka, gerakkan pintu ke posisi target (Animasi Sederhana)
    if (bIsOpen)
    {
        FVector CurrentLoc = GetActorLocation();
        FVector NewLoc = FMath::VInterpTo(CurrentLoc, TargetLocation, DeltaTime, 2.0f);
        SetActorLocation(NewLoc);
        return;
    }

    // Cek Quest Status (Polling sederhana, bisa dioptimasi pakai Delegate tapi ini cukup)
    if (RequiredQuestID != NAME_None)
    {
        ASlashCharacter* Player = Cast<ASlashCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
        if (Player && Player->GetQuestComponent())
        {
            // Cek apakah objektif membunuh Elite Enemy sudah selesai?
            if (Player->GetQuestComponent()->IsObjectiveCompleted(RequiredQuestID, RequiredObjectiveID))
            {
                bIsOpen = true;
                UE_LOG(LogTemp, Warning, TEXT("QuestGate: Objective Complete! Opening Gate..."));
            }
        }
    }
}

