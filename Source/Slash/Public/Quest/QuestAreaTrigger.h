// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuestTypes.h"
#include "QuestAreaTrigger.generated.h"

class UBoxComponent;
class ASlashCharacter;

UCLASS()
class SLASH_API AQuestAreaTrigger : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AQuestAreaTrigger();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger Settings")
	UBoxComponent* TriggerBox; // The actual trigger volume

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Trigger Settings")
	FName QuestIDToProgress; // ID dari quest yang akan diprogres oleh trigger ini

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Trigger Settings")
	FName ObjectiveIDToComplete; // ID dari objektif di dalam quest yang akan diselesaikan

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Trigger Settings")
	EQuestObjectiveType ObjectiveType; // Tipe objektif (misal: GoToLocation, FindClue)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Trigger Settings")
	bool bDeactivateAfterTrigger = true; // Apakah trigger akan menonaktifkan diri setelah satu kali picu

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Trigger Settings")
	bool bTriggerOnlyForActiveQuest = true; // Apakah trigger hanya bekerja jika QuestIDToProgress aktif

	// Opsional: Jika trigger ini memulai quest baru
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Trigger Settings")
	FQuestData NextQuestDataToStart; // Data quest baru yang akan dimulai setelah trigger

	// Fungsi yang dipanggil saat overlap
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Trigger")
	bool bSpawnEnemyOnTrigger = false; // Centang ini jika trigger ini adalah arena boss

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Trigger", meta = (EditCondition = "bSpawnEnemyOnTrigger"))
	TSubclassOf<AActor> EnemyClassToSpawn; // Class Boss (misal: BP_MageBoss)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Trigger", meta = (EditCondition = "bSpawnEnemyOnTrigger", MakeEditWidget = true))
	FVector EnemySpawnLocation; // Lokasi spawn (relatif terhadap trigger)

	UPROPERTY(EditAnywhere, Category = "Trigger Settings")
	FName TriggerID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Trigger")
	FName BossTag;

private:	
	// Called every frame
	bool bHasBeenTriggered = false;

};
