#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/TimelineComponent.h"
#include "TrapInterface.h"
#include "SpikeTrap.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class SLASH_API ASpikeTrap : public AActor, public ITrapInterface
{
	GENERATED_BODY()

public:
	ASpikeTrap();
	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	// --- KOMPONEN ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* RootComp;

	// Tiang Tengah (Sebagai Engsel Kiri)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* CylinderMesh;

	// Duri Kiri (Nempel ke Cylinder)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* LeftSpikeMesh;

	// Duri Kanan (Engsel Sendiri)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* RightSpikeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* ActivationTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* DamageZoneL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* DamageZoneR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Timeline")
	UTimelineComponent* TrapTimeline;

	UPROPERTY(EditAnywhere, Category = "Trap Settings")
	UCurveFloat* SpikeCurve;

	// --- SETTING ROTASI (EDITABLE) ---
	// Masukkan angka ini di Details Panel Blueprint nanti!

	// Rotasi tambahan untuk Cylinder (Kiri) saat menutup. Coba (Pitch=-90) atau (Roll=90)
	UPROPERTY(EditAnywhere, Category = "Trap Settings")
	FRotator LeftRotationOffset;

	// Rotasi tambahan untuk Duri Kanan saat menutup. Coba (Roll=-90)
	UPROPERTY(EditAnywhere, Category = "Trap Settings")
	FRotator RightRotationOffset;

	// --- LOGIKA INTERNAL ---
	FRotator CylStartRot, CylEndRot;
	FRotator RightStartRot, RightEndRot;

	bool bIsActive;
	bool bIsFrozen;
	FTimerHandle UnfreezeTimerHandle;

	UFUNCTION()
	void UpdateTrapRotation(float Value);

	UFUNCTION()
	void OnTrapFinished();

	UFUNCTION()
	void OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnDamageOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void UnfreezeTrap();

public:
	virtual void FreezeTrap(float Duration) override;
};