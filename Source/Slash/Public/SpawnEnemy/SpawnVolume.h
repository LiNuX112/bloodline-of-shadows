// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpawnVolume.generated.h"

class UBoxComponent; // Untuk bentuk volume spawn
class AEnemy; // Pastikan AEnemy Anda adalah kelas base musuh yang benar

UCLASS()
class SLASH_API ASpawnVolume : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ASpawnVolume();
	virtual void Tick(float DeltaTime) override;
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// Logika cari tanah (Copy dari ItemSpawner)
	bool GetRandomGroundPoint(FVector& OutLocation);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spawn Settings")
	UBoxComponent* SpawnBox; // Komponen visual dan kolisi untuk area spawn

	// Array kelas musuh yang bisa di-spawn di volume ini (dari Blueprint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn Settings")
	TArray<TSubclassOf<AEnemy>> EnemyClassesToSpawn; // Menggunakan AEnemy sebagai base class

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn Settings")
	int32 MaxEnemiesToSpawn = 5; // Jumlah maksimal musuh yang akan di-spawn

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn Settings")
	float SpawnInterval = 2.0f; // Interval antar spawn (jika spawn bertahap)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn Settings")
	bool bSpawnOnBeginPlay = true; // Apakah langsung spawn saat game dimulai

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn Settings")
	bool bSpawnOnOverlap = false; // Apakah spawn saat pemain masuk volume

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn Settings")
	float SpawnRadiusAroundPoint = 100.f; // Radius kecil di sekitar titik spawn yang ditemukan di NavMesh

	// Fungsi untuk spawn musuh
	void SpawnEnemies();

	// Fungsi yang dipanggil saat overlap (jika bSpawnOnOverlap true)
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:	
	int32 CurrentSpawnedEnemies = 0; // Menghitung musuh yang sudah di-spawn
	FTimerHandle SpawnTimerHandle; // Untuk spawn bertahap

	// Fungsi untuk menemukan lokasi spawn yang valid di NavMesh
	bool GetSpawnLocation(FVector& OutLocation);

	// Array untuk melacak musuh yang di-spawn oleh volume ini
	UPROPERTY()
	TArray<AEnemy*> SpawnedEnemyReferences;

	// DAFTAR TITIK PATROLI (Drag & Drop TargetPoint ke sini di Editor)
	UPROPERTY(EditInstanceOnly, Category = "Spawner Config")
	TArray<AActor*> PatrolPoints;

};
