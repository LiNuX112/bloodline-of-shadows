// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ItemSpawner.generated.h"

class UBoxComponent;

UCLASS()
class SLASH_API AItemSpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AItemSpawner();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// Fungsi untuk spawn satu item
	void SpawnItem();

	// Fungsi untuk mencari titik tanah yang valid
	bool GetRandomGroundPoint(FVector& OutLocation);

	UPROPERTY(EditAnywhere, Category = "Spawner Config")
	float SpawnHeightOffset = 0.0f;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

private:
	// Komponen Box untuk visualisasi area spawn di Editor
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	UBoxComponent* SpawnArea;

	// Daftar Item yang ingin di-spawn (Gold, Breakable Pot, dll)
	UPROPERTY(EditAnywhere, Category = "Spawner Config")
	TArray<TSubclassOf<AActor>> ItemClasses;

	// Berapa banyak item yang ingin di-spawn di area ini
	UPROPERTY(EditAnywhere, Category = "Spawner Config")
	int32 SpawnCount = 10;

	// Offset ketinggian (Jaga-jaga kalau pivot item ada di tengah, biar gak nanem)
	UPROPERTY(EditAnywhere, Category = "Spawner Config")
	float GroundOffset = 10.f;

};
