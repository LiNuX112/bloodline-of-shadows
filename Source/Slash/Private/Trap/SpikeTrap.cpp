// Fill out your copyright notice in the Description page of Project Settings.


#include "Trap/SpikeTrap.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Components/AttributeComponent.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ASpikeTrap::ASpikeTrap()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("RootComp"));
	SetRootComponent(RootComp);

	// 1. Cylinder (Tiang Tengah) - Nempel ke Root
	CylinderMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cylinder"));
	CylinderMesh->SetupAttachment(RootComp);

	// 2. Duri Kiri - NEMPEL KE CYLINDER (PENTING! Agar mengayun)
	LeftSpikeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftSpikeMesh"));
	LeftSpikeMesh->SetupAttachment(CylinderMesh);

	// 3. Duri Kanan - Nempel ke Root (Punya engsel sendiri di mesh-nya)
	RightSpikeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightSpikeMesh"));
	RightSpikeMesh->SetupAttachment(RootComp);

	// 4. Trigger & Damage
	ActivationTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("ActivationTrigger"));
	ActivationTrigger->SetupAttachment(RootComp);

	DamageZoneL = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageZoneL"));
	DamageZoneL->SetupAttachment(LeftSpikeMesh); // Ikut duri kiri

	DamageZoneR = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageZoneR"));
	DamageZoneR->SetupAttachment(RightSpikeMesh); // Ikut duri kanan

	TrapTimeline = CreateDefaultSubobject<UTimelineComponent>(TEXT("TrapTimeline"));

	bIsActive = false;
	bIsFrozen = false;

	// Default Value (Bisa diubah di Blueprint Editor)
	// Berdasarkan analisa Blueprint Anda:
	// Cylinder (Kiri): Pitch 90 -> 0 (Berarti offset -90 di Pitch)
	// Kanan: Roll 0 -> -90 (Berarti offset -90 di Roll)
	LeftRotationOffset = FRotator(-90.f, 0.f, 0.f); // Pitch, Yaw, Roll
	RightRotationOffset = FRotator(0.f, 0.f, -90.f);
}

void ASpikeTrap::BeginPlay()
{
	Super::BeginPlay();

	// Simpan rotasi awal (Posisi Terbuka)
	CylStartRot = CylinderMesh->GetRelativeRotation();
	RightStartRot = RightSpikeMesh->GetRelativeRotation();

	// Hitung target rotasi (Posisi Tertutup)
	CylEndRot = CylStartRot + LeftRotationOffset;
	RightEndRot = RightStartRot + RightRotationOffset;

	// Binding
	ActivationTrigger->OnComponentBeginOverlap.AddDynamic(this, &ASpikeTrap::OnTriggerOverlap);
	DamageZoneL->OnComponentBeginOverlap.AddDynamic(this, &ASpikeTrap::OnDamageOverlap);
	DamageZoneR->OnComponentBeginOverlap.AddDynamic(this, &ASpikeTrap::OnDamageOverlap);

	// Timeline
	if (SpikeCurve)
	{
		FOnTimelineFloat TimelineCallback;
		TimelineCallback.BindUFunction(this, FName("UpdateTrapRotation"));
		FOnTimelineEvent TimelineFinishedCallback;
		TimelineFinishedCallback.BindUFunction(this, FName("OnTrapFinished"));

		TrapTimeline->AddInterpFloat(SpikeCurve, TimelineCallback);
		TrapTimeline->SetTimelineFinishedFunc(TimelineFinishedCallback);
		TrapTimeline->SetLooping(false);
	}
}

void ASpikeTrap::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ASpikeTrap::OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor->IsA(ACharacter::StaticClass()) && !bIsActive && !bIsFrozen)
	{
		bIsActive = true;
		TrapTimeline->PlayFromStart();
	}
}

void ASpikeTrap::OnDamageOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Pastikan yang kena adalah Karakter
	if (OtherActor && OtherActor->IsA(ACharacter::StaticClass()))
	{
		float DamageAmount = 10000.f; // Default besar

		// Coba ambil Attribute Component dari aktor yang kena
		// Kita butuh include "Components/AttributeComponent.h" di bagian atas file ini
		UActorComponent* Comp = OtherActor->GetComponentByClass(UAttributeComponent::StaticClass());
		if (Comp)
		{
			UAttributeComponent* Attributes = Cast<UAttributeComponent>(Comp);
			if (Attributes)
			{
				// Berikan damage sebesar Max HP + 1 supaya PASTI mati
				DamageAmount = Attributes->GetMaxHealth() + 10.f;
			}
		}

		UGameplayStatics::ApplyDamage(
			OtherActor,
			DamageAmount, // Damage dinamis
			nullptr,
			this,
			UDamageType::StaticClass()
		);

		UE_LOG(LogTemp, Warning, TEXT("PLAYER TERKENA TRAP! Instant Kill Damage: %.1f"), DamageAmount);
	}
}

void ASpikeTrap::UpdateTrapRotation(float Value)
{
	// Putar Cylinder (yang membawa Duri Kiri) dan Duri Kanan
	FRotator NewCylRot = FMath::Lerp(CylStartRot, CylEndRot, Value);
	FRotator NewRightRot = FMath::Lerp(RightStartRot, RightEndRot, Value);

	CylinderMesh->SetRelativeRotation(NewCylRot);
	RightSpikeMesh->SetRelativeRotation(NewRightRot);
}

void ASpikeTrap::OnTrapFinished()
{
	if (TrapTimeline->GetPlaybackPosition() > 0.0f)
		TrapTimeline->Reverse();
	else
		bIsActive = false;
}

void ASpikeTrap::FreezeTrap(float Duration)
{
	bIsFrozen = true;
	TrapTimeline->Stop();
	UE_LOG(LogTemp, Warning, TEXT("TRAP BEKU!"));
	GetWorldTimerManager().SetTimer(UnfreezeTimerHandle, this, &ASpikeTrap::UnfreezeTrap, Duration, false);
}

void ASpikeTrap::UnfreezeTrap()
{
	bIsFrozen = false;
	if (bIsActive)
	{
		if (TrapTimeline->IsReversing()) TrapTimeline->Reverse();
		else TrapTimeline->Play();
	}
}