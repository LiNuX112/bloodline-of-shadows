// Fill out your copyright notice in the Description page of Project Settings.


#include "Quest/QuestAreaTrigger.h"
#include "Components/BoxComponent.h"
#include "Characters/SlashCharacter.h" // Include SlashCharacter untuk GetQuestComponent
#include "Quest/QuestComponent.h" // Include QuestComponent
#include "Kismet/GameplayStatics.h"

// Sets default values
AQuestAreaTrigger::AQuestAreaTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	RootComponent = TriggerBox;
	TriggerBox->SetBoxExtent(FVector(100.f, 100.f, 100.f)); // Ukuran default
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly); // <<< Pastikan ini tetap QueryOnly
	TriggerBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap); // Pastikan overlap dengan Pawn

}

// Called when the game starts or when spawned
void AQuestAreaTrigger::BeginPlay()
{
	Super::BeginPlay();

	ASlashCharacter* Player = Cast<ASlashCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));

	// DEBUG LOG: Cek apakah ID Trigger valid
	UE_LOG(LogTemp, Warning, TEXT("Trigger BeginPlay: ID=%s, BossTag=%s"), *TriggerID.ToString(), *BossTag.ToString());

	if (Player && TriggerID != NAME_None)
	{
		if (Player->IsTriggerAlreadyActivated(TriggerID))
		{
			UE_LOG(LogTemp, Warning, TEXT("Trigger SUDAH AKTIF sebelumnya. Mengecek status Boss..."));

			// Cek apakah Boss ini sudah mati?
			if (bSpawnEnemyOnTrigger && BossTag != NAME_None)
			{
				if (!Player->IsBossDefeated(BossTag))
				{
					// === BOSS BELUM MATI -> WAJIB RESPAWN ===
					UE_LOG(LogTemp, Warning, TEXT("Boss BELUM MATI! Mencoba Respawn..."));

					FVector SpawnLoc = GetActorLocation() + EnemySpawnLocation;
					FRotator SpawnRot = FRotator::ZeroRotator;
					FActorSpawnParameters SpawnParams;
					SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

					AActor* SpawnedActor = GetWorld()->SpawnActor<AActor>(EnemyClassToSpawn, SpawnLoc, SpawnRot, SpawnParams);

					if (SpawnedActor)
					{
						if (APawn* BossPawn = Cast<APawn>(SpawnedActor))
						{
							BossPawn->SpawnDefaultController();
						}
						UE_LOG(LogTemp, Warning, TEXT("SUKSES! Boss Respawned via Load Game Logic."));
					}
					else
					{
						UE_LOG(LogTemp, Error, TEXT("GAGAL! SpawnActor mengembalikan null. Cek EnemyClassToSpawn di Blueprint!"));
					}
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("Boss SUDAH MATI. Trigger aman untuk dihancurkan."));
				}
			}

			// Hancurkan trigger karena tugasnya selesai (entah boss respawn atau memang sudah mati)
			Destroy();
			return;
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Trigger BELUM pernah aktif. Siap menunggu player."));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Trigger ID kosong atau Player null!"));
	}

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AQuestAreaTrigger::OnOverlapBegin);
		UE_LOG(LogTemp, Warning, TEXT("QuestAreaTrigger: OnComponentBeginOverlap delegate bound for %s."), *GetName());
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("QuestAreaTrigger: TriggerBox is NULL in BeginPlay for %s!"), *GetName());
	}
}

// Called every frame
void AQuestAreaTrigger::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AQuestAreaTrigger::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	DrawDebugBox(GetWorld(), GetActorLocation(), TriggerBox->GetScaledBoxExtent(), FColor::Red, false, 5.0f, 0, 5.0f); // Akan muncul merah 5 detik

	UE_LOG(LogTemp, Warning, TEXT("QuestAreaTrigger: !!! UNIVERSAL OVERLAP DETECTED !!! - OtherActor: %s, OtherComp: %s, ObjectType: %s"),
		*OtherActor->GetName(),
		*OtherComp->GetName(),
		*UEnum::GetValueAsString(OtherActor->GetRootComponent()->GetCollisionObjectType())); // Get ObjectType of the overlapping actor's root

	if (bDeactivateAfterTrigger && bHasBeenTriggered) return;

	ASlashCharacter* PlayerCharacter = Cast<ASlashCharacter>(OtherActor);
	if (PlayerCharacter)
	{
		UQuestComponent* PlayerQuestComponent = PlayerCharacter->GetQuestComponent();
		if (PlayerQuestComponent)
		{
			bool bPerformAction = true;
			if (bTriggerOnlyForActiveQuest)
			{
				EQuestStatus CurrentQuestStatus = PlayerQuestComponent->GetQuestStatus(QuestIDToProgress);
				bPerformAction = (CurrentQuestStatus == EQuestStatus::Active || CurrentQuestStatus == EQuestStatus::NotStarted);
				// Log ini akan sangat membantu Anda
				UE_LOG(LogTemp, Warning, TEXT("QuestAreaTrigger: Checking quest '%s' status. Current: %s. Performing action: %s"), *QuestIDToProgress.ToString(), *UEnum::GetValueAsString(CurrentQuestStatus), bPerformAction ? TEXT("True") : TEXT("False"));
			}

			if (bPerformAction)
			{
				// --- Bagian Utama Logika ---
				// 1. Coba progress objektif yang ada
				if (ObjectiveIDToComplete != NAME_None)
				{
					PlayerQuestComponent->CompleteObjective(ObjectiveType, ObjectiveIDToComplete, 1);
					UE_LOG(LogTemp, Warning, TEXT("QuestAreaTrigger: Objective '%s' completed for quest '%s'."), *ObjectiveIDToComplete.ToString(), *QuestIDToProgress.ToString());
				}

				// 2. Jika ada quest baru, mulai quest tersebut
				if (NextQuestDataToStart.QuestID != NAME_None)
				{
					// Panggil StartQuest(), UQuestComponent akan menangani sisanya
					PlayerQuestComponent->StartQuest(NextQuestDataToStart);
					UE_LOG(LogTemp, Warning, TEXT("QuestAreaTrigger: Starting next quest '%s'."), *NextQuestDataToStart.QuestID.ToString());
				}

				if (bSpawnEnemyOnTrigger && EnemyClassToSpawn)
				{
					// 1. Hitung Lokasi Spawn
					FVector SpawnLoc = GetActorLocation() + EnemySpawnLocation;
					FRotator SpawnRot = FRotator::ZeroRotator;

					// 2. === INI YANG KEMARIN HILANG (Deklarasi SpawnParams) ===
					FActorSpawnParameters SpawnParams;
					SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
					// ==========================================================

					// 3. Spawn Boss dengan Parameter di atas
					AActor* SpawnedActor = GetWorld()->SpawnActor<AActor>(EnemyClassToSpawn, SpawnLoc, SpawnRot, SpawnParams);

					// 4. Solusi Paksa Controller (Agar Boss tidak diam)
					if (SpawnedActor)
					{
						if (APawn* BossPawn = Cast<APawn>(SpawnedActor))
						{
							BossPawn->SpawnDefaultController(); // Paksa punya otak
						}

						UE_LOG(LogTemp, Warning, TEXT("QuestAreaTrigger: BOSS SPAWNED SUCCESSFULLY!"));
					}

					// 5. Matikan trigger agar boss tidak spawn double
					bSpawnEnemyOnTrigger = false;
				}

				// 2. SIMPAN STATUS KE SAVE GAME
				if (TriggerID != NAME_None)
				{
					PlayerCharacter->AddActivatedTrigger(TriggerID);
					// Opsional: PlayerCharacter->SaveGame();
				}

				if (bDeactivateAfterTrigger)
				{
					bHasBeenTriggered = true;
					TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					// Kita destroy saja biar bersih, karena statusnya sudah disimpan
					Destroy();
				}
			}
		}
	}
}

