// Fill out your copyright notice in the Description page of Project Settings.


#include "SpawnEnemy/SpawnVolume.h"
#include "Components/BoxComponent.h"
#include "Enemy/Enemy.h" // Pastikan include ke base class musuh Anda
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h" // Untuk UNavigationSystemV1
#include "GameFramework/Character.h" // Untuk ACharacter (Player)
#include "TimerManager.h" // Wajib ada untuk timer
#include "Kismet/KismetMathLibrary.h" // Untuk RandomPointInBoundingBox

// Sets default values
ASpawnVolume::ASpawnVolume()
{
	// Set tick off untuk performa maksimal
	PrimaryActorTick.bCanEverTick = false;

	SpawnBox = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnBox"));
	RootComponent = SpawnBox;
	SpawnBox->SetBoxExtent(FVector(500.f, 500.f, 200.f));
	SpawnBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SpawnBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	// Agar bisa mendeteksi pemain masuk
	SpawnBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
}

// Called when the game starts or when spawned
void ASpawnVolume::BeginPlay()
{
	Super::BeginPlay();

	if (bSpawnOnOverlap)
	{
		SpawnBox->OnComponentBeginOverlap.AddDynamic(this, &ASpawnVolume::OnOverlapBegin);
	}
	else if (bSpawnOnBeginPlay)
	{
		SpawnEnemies();
	}
}

void ASpawnVolume::SpawnEnemies()
{
	if (EnemyClassesToSpawn.Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("SpawnVolume: No enemy classes assigned to spawn!"));
		return;
	}

	// [LEVEL PRO] Gunakan Weak Pointer ke diri sendiri (this)
	TWeakObjectPtr<ASpawnVolume> WeakSelf(this);

	for (int32 i = 0; i < MaxEnemiesToSpawn; ++i)
	{
		// ==========================================
		// KASUS 1: Spawn Instan (Tanpa Timer)
		// ==========================================
		if (SpawnInterval <= 0.f)
		{
			FVector SpawnLocation;
			if (GetSpawnLocation(SpawnLocation))
			{
				TSubclassOf<AEnemy> ChosenClass = EnemyClassesToSpawn[FMath::RandRange(0, EnemyClassesToSpawn.Num() - 1)];
				FActorSpawnParameters SpawnParams;
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

				AEnemy* SpawnedEnemy = GetWorld()->SpawnActor<AEnemy>(ChosenClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);

				if (SpawnedEnemy)
				{
					// --- [LOGIKA BARU: SET PATROL] ---
					if (PatrolPoints.Num() > 0)
					{
						SpawnedEnemy->SetupSpawnedPatrol(PatrolPoints);
					}
					// ---------------------------------

					SpawnedEnemyReferences.Add(SpawnedEnemy);
					CurrentSpawnedEnemies++;
				}
			}
			continue;
		}

		// ==========================================
		// KASUS 2: Spawn Pakai Timer (Bertahap)
		// ==========================================
		FTimerHandle TempHandle;

		GetWorldTimerManager().SetTimer(TempHandle, [WeakSelf]()
			{
				// 1. CEK NYAWA
				if (!WeakSelf.IsValid()) return;

				// 2. AMBIL REFERENCE
				ASpawnVolume* Self = WeakSelf.Get();

				// 3. JALANKAN LOGIKA (Pakai 'Self->')
				FVector SpawnLocation;
				if (Self->GetSpawnLocation(SpawnLocation))
				{
					if (Self->EnemyClassesToSpawn.Num() > 0)
					{
						TSubclassOf<AEnemy> ChosenClass = Self->EnemyClassesToSpawn[FMath::RandRange(0, Self->EnemyClassesToSpawn.Num() - 1)];

						FActorSpawnParameters SpawnParams;
						SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

						AEnemy* SpawnedEnemy = Self->GetWorld()->SpawnActor<AEnemy>(ChosenClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);

						if (SpawnedEnemy)
						{
							// --- [LOGIKA BARU: SET PATROL DI DALAM TIMER] ---
							if (Self->PatrolPoints.Num() > 0)
							{
								SpawnedEnemy->SetupSpawnedPatrol(Self->PatrolPoints);
							}
							// ------------------------------------------------

							Self->SpawnedEnemyReferences.Add(SpawnedEnemy);
							Self->CurrentSpawnedEnemies++;
						}
					}
				}
			}, SpawnInterval * i, false);
	}
}

void ASpawnVolume::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ACharacter* PlayerCharacter = Cast<ACharacter>(OtherActor);
	// Pastikan actor valid dan punya tag Player
	if (PlayerCharacter && PlayerCharacter->ActorHasTag(FName("Player")) && CurrentSpawnedEnemies == 0)
	{
		SpawnEnemies();
		if (SpawnBox)
		{
			SpawnBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

bool ASpawnVolume::GetSpawnLocation(FVector& OutLocation)
{
	// [LEVEL PRO] Defense in Depth: Cek apakah SpawnBox Valid
	if (!SpawnBox)
	{
		return false; // Mencegah crash jika Box Component hilang
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSys || EnemyClassesToSpawn.Num() == 0) return false;

	FNavLocation NavLocation;
	FVector Origin = GetActorLocation();
	FVector Extent = SpawnBox->GetScaledBoxExtent(); // Aman karena sudah dicek di atas

	// Prioritas 1: Random Point di NavMesh (Lebih Akurat)
	if (NavSys->GetRandomPointInNavigableRadius(Origin, FMath::Max(Extent.X, Extent.Y), NavLocation))
	{
		FVector BoxMin = Origin - Extent;
		FVector BoxMax = Origin + Extent;

		// Validasi apakah titik NavMesh ada di dalam Kotak Volume
		if (NavLocation.Location.X >= BoxMin.X && NavLocation.Location.X <= BoxMax.X &&
			NavLocation.Location.Y >= BoxMin.Y && NavLocation.Location.Y <= BoxMax.Y)
		{
			OutLocation = NavLocation.Location + FVector(0, 0, 10.f);
			return true;
		}
	}

	// Prioritas 2: Fallback (Coba paksa cari titik di dalam box)
	for (int i = 0; i < 10; ++i)
	{
		FVector RandomPointInBox = UKismetMathLibrary::RandomPointInBoundingBox(Origin, Extent);
		if (NavSys->ProjectPointToNavigation(RandomPointInBox, NavLocation, FVector(100.f, 100.f, 100.f)))
		{
			OutLocation = NavLocation.Location + FVector(0, 0, 10.f);
			return true;
		}
	}

	return false;
}

void ASpawnVolume::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}