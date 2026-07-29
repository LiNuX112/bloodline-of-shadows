// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/ItemSpawner.h"
#include "Components/BoxComponent.h"
#include "Kismet/KismetMathLibrary.h"

// Sets default values
AItemSpawner::AItemSpawner()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	SpawnArea = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnArea"));
	SetRootComponent(SpawnArea);

	// Default size, nanti bisa di-scale di editor
	SpawnArea->SetBoxExtent(FVector(500.f, 500.f, 100.f));

	// [FIX] Matikan collision untuk SpawnArea. 
	// Jika menyala, line trace akan menabrak atap box ini sendiri (item ngambang)
	// dan pemain akan berjalan di atas invisible box / tenggelam di dalamnya.
	SpawnArea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SpawnArea->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
}

// Called when the game starts or when spawned
void AItemSpawner::BeginPlay()
{
	Super::BeginPlay();
	
	// [FIX] Memaksa ulang collision saat game berjalan (Runtime).
	// Mengubah di konstruktor C++ kadang tidak mempan jika file Blueprint sudah terlanjur di-save (serialized).
	if (SpawnArea)
	{
		SpawnArea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SpawnArea->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	}

	// Pastikan ada class yang di-set biar gak crash
	if (ItemClasses.Num() > 0)
	{
		for (int32 i = 0; i < SpawnCount; i++)
		{
			SpawnItem();
		}
	}
}

void AItemSpawner::SpawnItem()
{
	FVector GroundLocation; // Lokasi murni tanah

	// Coba cari tanah. Jika ketemu, spawn itemnya.
	if (GetRandomGroundPoint(GroundLocation))
	{
		// Pilih class random dari array (Misal: kadang Gold, kadang Pot)
		int32 Selection = FMath::RandRange(0, ItemClasses.Num() - 1);
		TSubclassOf<AActor> SelectedClass = ItemClasses[Selection];

		if (SelectedClass)
		{
			// Rotasi acak (Yaw) biar gak kaku menghadap ke satu arah semua
			FRotator SpawnRotation = FRotator(0.f, FMath::RandRange(0.f, 360.f), 0.f);

			AActor* SpawnedItem = GetWorld()->SpawnActor<AActor>(SelectedClass, GroundLocation, SpawnRotation);
			if (SpawnedItem)
			{
				// [FITUR BARU] Deteksi otomatis batas bawah item untuk diletakkan presisi di tanah
				FVector Origin;
				FVector Extent;
				// Ambil batas luar dari mesh item (Origin = titik tengah mesh, Extent = seberapa besar meshnya)
				SpawnedItem->GetActorBounds(false, Origin, Extent);

				// Cari tahu Z terendah (dasar) dari item ini di dunia nyata
				float BottomZ = Origin.Z - Extent.Z;

				// Hitung seberapa jauh jarak dari titik dasar item ke permukaan tanah
				// Jika positif berarti item tenggelam, jika negatif berarti item terbang
				float ZOffset = GroundLocation.Z - BottomZ;

				// Koreksi posisinya
				FVector NewLoc = SpawnedItem->GetActorLocation();
				NewLoc.Z += ZOffset + GroundOffset; // Tambahkan kompensasi + offset tambahan pilihan user
				
				SpawnedItem->SetActorLocation(NewLoc);
			}
		}
	}
}

bool AItemSpawner::GetRandomGroundPoint(FVector& OutLocation)
{
	// 1. Ambil batasan box (Extent) dan Lokasi Spawner
	FVector BoxOrigin = SpawnArea->GetComponentLocation();
	FVector BoxExtent = SpawnArea->GetScaledBoxExtent();

	// 2. Acak titik X dan Y dalam box
	FVector RandomPoint = UKismetMathLibrary::RandomPointInBoundingBox(BoxOrigin, BoxExtent);

	// 3. Siapkan Line Trace
	// Start: Dari ATAS Box (Z + Extent Z)
	// End: Ke BAWAH Box (Z - Extent Z - Extra biar pasti kena tanah)
	FVector Start = FVector(RandomPoint.X, RandomPoint.Y, BoxOrigin.Z + BoxExtent.Z);
	FVector End = FVector(RandomPoint.X, RandomPoint.Y, BoxOrigin.Z - BoxExtent.Z - 1000.f);

	FHitResult HitResult;

	// Kita trace ke WorldStatic (Tanah/Landscape) TAPI secara khusus mengecek "Object Type"
	// Ini memastikan laser kita TEMBUS melewati Pot/Item lain (yang biasanya WorldDynamic) 
	// dan HANYA berhenti saat menabrak tanah/lantai.
	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldStatic);

	bool bHit = GetWorld()->LineTraceSingleByObjectType(
		HitResult,
		Start,
		End,
		ObjectQueryParams
	);

	if (bHit)
	{
		// Jika kena tanah, langsung berikan titik pastinya tanpa offset apapun dulu
		OutLocation = HitResult.ImpactPoint;
		return true;
	}

	return false;
}

// Called every frame
void AItemSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

