// Fill out your copyright notice in the Description page of Project Settings.


#include "FireBall/FireballProjectile.h"
#include "Components/SphereComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/AttributeComponent.h"
#include "Data/GameDataTypes.h"
#include "Enemy/Enemy.h"
#include "DrawDebugHelpers.h" 
#include "Engine/DamageEvents.h"
#include "Engine/StaticMeshActor.h"
#include "Characters/SlashCharacter.h"
#include "Items/Item.h" // [FIX] Added to ignore items


AFireballProjectile::AFireballProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	SetRootComponent(Sphere);
	Sphere->SetSphereRadius(20.f);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Sphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);

	// Hanya Pawn (Capsule enemy/player) yang di-overlap untuk trigger ledakan
	Sphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);

	// Dinding & lantai (WorldStatic) memblokir fireball secara fisik
	Sphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldStatic, ECollisionResponse::ECR_Block);

	// WorldDynamic di-Ignore: fireball menembus mesh dan berhenti di capsule / dinding saja
	Sphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic, ECollisionResponse::ECR_Ignore);

	// Pastikan overlap event aktif agar OnSphereOverlap terpanggil
	Sphere->SetGenerateOverlapEvents(true);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->InitialSpeed = 1500.f;
	ProjectileMovement->MaxSpeed = 1500.f;
	ProjectileMovement->ProjectileGravityScale = 0.f;
	ProjectileMovement->bShouldBounce = false;

	InitialLifeSpan = 10.f;
}

void AFireballProjectile::BeginPlay()
{
	Super::BeginPlay();
	
	// [FIX BOSS] Paksa ulang Collision di BeginPlay untuk menimpa jika ada error di Blueprint
	if (Sphere)
	{
		Sphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Sphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		Sphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
		// Overlap WorldDynamic (Mesh pemain) sebagai cadangan jika Capsule gagal mendeteksi
		Sphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic, ECollisionResponse::ECR_Overlap);
		Sphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldStatic, ECollisionResponse::ECR_Block);
		Sphere->SetGenerateOverlapEvents(true);
	}

	if (AActor* MyOwner = GetOwner())
	{
		Sphere->IgnoreActorWhenMoving(MyOwner, true);

		// [FIX BOSS] Deteksi otomatis apakah ini Fireball milik Musuh atau Pemain
		// Jika yang menembak punya tag "Enemy", maka ini adalah fireball musuh.
		bIsEnemyProjectile = MyOwner->ActorHasTag(FName("Enemy"));
	}

	Sphere->OnComponentBeginOverlap.AddDynamic(this, &AFireballProjectile::OnSphereOverlap);
	Sphere->OnComponentHit.AddDynamic(this, &AFireballProjectile::OnSphereHit);

	if (ProjectileEffect)
	{
		UGameplayStatics::SpawnEmitterAttached(
			ProjectileEffect,
			GetRootComponent(),
			NAME_None,
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget,
			true
		);
	}
	else if (ProjectileNiagaraEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAttached(
			ProjectileNiagaraEffect,
			GetRootComponent(),
			NAME_None,
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget,
			true
		);
	}
}

void AFireballProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// ============================================================
// FUNGSI INTI: Ledakan Area
// Dipanggil dari OnSphereOverlap maupun OnSphereHit
// Mencari semua enemy dalam ExplosionRadius lalu memberi damage
// ============================================================
void AFireballProjectile::ExplodeAtLocation(const FVector& ImpactPoint)
{
	// Guard: pastikan hanya meledak sekali
	// Mencegah OnSphereHit & OnSphereOverlap keduanya memicu ledakan
	if (bExploded) return;
	bExploded = true;

	AActor* HitterActor = GetOwner();

	// Ambil controller dengan cara yang lebih aman
	AController* HitterController = GetInstigatorController();
	if (!HitterController && HitterActor)
	{
		APawn* OwnerAsPawn = Cast<APawn>(HitterActor);
		if (OwnerAsPawn) HitterController = OwnerAsPawn->GetController();
	}

	// === SPAWN EFEK & SUARA LEDAKAN ===
	if (HitEffect)
	{
		UGameplayStatics::SpawnEmitterAtLocation(this, HitEffect, ImpactPoint);
	}
	else if (HitNiagaraEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, HitNiagaraEffect, ImpactPoint);
	}

	if (HitSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, HitSound, ImpactPoint);
	}

	// === AREA DAMAGE: Cari semua actor di sekitar titik ledakan ===
	TArray<AActor*> OverlappedActors;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;

	// Cari di channel Pawn (capsule) dan WorldDynamic (mesh enemy)
	// agar area damage mendeteksi enemy dari kedua komponen
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECollisionChannel::ECC_Pawn));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECollisionChannel::ECC_WorldDynamic));

	// Daftar actor yang diabaikan
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);
	if (HitterActor) ActorsToIgnore.Add(HitterActor);

	UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		ImpactPoint,
		ExplosionRadius,
		ObjectTypes,
		nullptr,          // Filter class: nullptr = semua class
		ActorsToIgnore,
		OverlappedActors
	);

	// Aktifkan baris ini untuk melihat radius ledakan di PIE (debug):
	// DrawDebugSphere(GetWorld(), ImpactPoint, ExplosionRadius, 16, FColor::Orange, false, 2.f);

	for (AActor* HitActor : OverlappedActors)
	{
		if (!IsValid(HitActor)) continue;

		if (bIsEnemyProjectile)
		{
			// Fireball milik Boss: jangan lukai sesama musuh (opsional, biar boss gak bunuh temannya sendiri)
			if (HitActor->ActorHasTag(FName("Enemy"))) continue;

			// Damage the player
			FDamageEvent DamageEvent;
			HitActor->TakeDamage(Damage, DamageEvent, HitterController, HitterActor);
			
			IHitInterface* HitInterface = Cast<IHitInterface>(HitActor);
			if (HitInterface)
			{
				HitInterface->Execute_GetHit(HitActor, ImpactPoint, HitterActor);
			}
		}
		else
		{
			// Fireball milik Player: hanya actor bertag "Enemy" yang kena damage
			if (!HitActor->ActorHasTag(FName("Enemy"))) continue;
			if (HitActor->ActorHasTag(FName("Dead"))) continue;

			UE_LOG(LogTemp, Warning, TEXT("Fireball Area Damage -> %s (%.0f dmg)"),
				*HitActor->GetName(), Damage);

			ASlashCharacter* PlayerChar = Cast<ASlashCharacter>(HitterActor);
			if (PlayerChar && PlayerChar->OnSkillDamageApplied.IsBound())
			{
				PlayerChar->OnSkillDamageApplied.Broadcast(HitActor, Damage);
			}
			else
			{
				FDamageEvent DamageEvent;
				HitActor->TakeDamage(Damage, DamageEvent, HitterController, HitterActor);
			}

			IHitInterface* HitInterface = Cast<IHitInterface>(HitActor);
			if (HitInterface)
			{
				HitInterface->Execute_GetHit(HitActor, ImpactPoint, HitterActor);
			}
		}
	}

	// Hancurkan proyektil setelah semua damage selesai diproses
	Destroy();
}

// ============================================================
// Dipicu saat fireball menyentuh ECC_Pawn (capsule enemy)
// Langsung meledak di posisi tersebut
// ============================================================
void AFireballProjectile::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!IsValid(OtherActor)) return;

	// Abaikan owner (si penembak tidak kena fireball sendiri)
	if (OtherActor == GetOwner()) return;

	// Abaikan item-item di tanah (gold, soul, dsb) agar fireball tidak meledak konyol
	if (OtherActor->IsA(AItem::StaticClass())) return;

	// [FIX BOSS] Logika benturan berbeda tergantung siapa yang menembak:
	if (bIsEnemyProjectile)
	{
		// Fireball Boss: Meledak kalau kena siapapun KECUALI sesama musuh
		if (OtherActor->ActorHasTag(FName("Enemy"))) return;
	}
	else
	{
		// Fireball Player: Hanya meledak kalau kena "Enemy"
		if (!OtherActor->ActorHasTag(FName("Enemy"))) return;
	}

	UE_LOG(LogTemp, Warning, TEXT("Fireball Overlap with: %s -> Explode!"),
		*OtherActor->GetName());

	FVector ImpactPoint = (bFromSweep && SweepResult.bBlockingHit)
		? FVector(SweepResult.ImpactPoint)
		: GetActorLocation();

	ExplodeAtLocation(ImpactPoint);
}

// ============================================================
// Dipicu saat fireball menabrak WorldStatic (lantai, dinding)
// Tetap meledak dan damage enemy dalam radius
// ============================================================
void AFireballProjectile::OnSphereHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	UE_LOG(LogTemp, Warning, TEXT("Fireball Hit Surface: %s → Area Explode!"),
		OtherActor ? *OtherActor->GetName() : TEXT("Unknown"));

	// Meledak di titik tumbukan → area damage ke enemy dalam radius
	ExplodeAtLocation(Hit.Location);
}