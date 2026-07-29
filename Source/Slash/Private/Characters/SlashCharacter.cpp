// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/SlashCharacter.h"
#include "EngineUtils.h"
#include "Components/Widget.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SphereComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GroomComponent.h"
#include "Components/AttributeComponent.h"
#include "Items/Item.h"
#include "Items/Weapons/Weapon.h"
#include "Animation/AnimMontage.h"
#include "HUD/SlashHUD.h"
#include "HUD/SlashOverlay.h"
#include "Components/CanvasPanel.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "FireBall/FireballProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Items/Soul.h"
#include "Items/Treasure.h"
#include "Data/GameDataTypes.h"
#include "Voice/VoiceCommandComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/KismetMathLibrary.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/DamageEvents.h"
#include "Dialog/DialogueComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Components/CapsuleComponent.h"
#include "Skill/SkillDataStruct.h"
#include "Trap/TrapInterface.h" // Agar kenal perintah Freeze
#include "SlashSaveGame.h"
#include "Instance/SlashGameInstance.h"
#include "Kismet/KismetSystemLibrary.h" // Untuk Sphere Overlap
#include "Quest/QuestComponent.h"
#include "Items/EndGameItem.h"



ASlashCharacter::ASlashCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationPitch = false; // Disable pitch rotation for the character
	bUseControllerRotationYaw = false; // Disable yaw rotation for the character
	bUseControllerRotationRoll = false; // Disable roll rotation for the character

	GetCharacterMovement()->bOrientRotationToMovement = true; // Character will rotate to face the direction of movement
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 400.0f, 0.0f); // Set rotation rate for the character

	GetMesh()->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
	GetMesh()->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic, ECollisionResponse::ECR_Overlap);
	GetMesh()->SetGenerateOverlapEvents(true);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->TargetArmLength = 300.0f; // The camera follows at this distance behind the character

	ViewCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ViewCamera"));
	ViewCamera->SetupAttachment(CameraBoom);

	Hair = CreateDefaultSubobject<UGroomComponent>(TEXT("Hair"));
	Hair->SetupAttachment(GetMesh());
	Hair->AttachmentName = FString("head"); // Attach hair to a specific socket on the mesh

	Eyebrows = CreateDefaultSubobject<UGroomComponent>(TEXT("Eyebrows"));
	Eyebrows->SetupAttachment(GetMesh());
	Eyebrows->AttachmentName = FString("head"); // Attach eyebrows to the same socket as hair

	if (GetCapsuleComponent())
	{
		GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &ASlashCharacter::OnCharacterCapsuleOverlapBegin);
		GetCapsuleComponent()->OnComponentEndOverlap.AddDynamic(this, &ASlashCharacter::OnCharacterCapsuleOverlapEnd);
		UE_LOG(LogTemp, Warning, TEXT("SlashCharacter: CapsuleComponent overlap delegates bound."));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("SlashCharacter: CapsuleComponent is NULL, cannot bind overlap delegates."));
	}

	QuestComponent = CreateDefaultSubobject<UQuestComponent>(TEXT("QuestComponent")); // <<< Inisialisasi komponen
}

bool ASlashCharacter::IsTriggerAlreadyActivated(FName TriggerID)
{
	return ActivatedTriggersList.Contains(TriggerID);
}

void ASlashCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Update Timer Fireball
	if (CooldownTimerFireball > 0.f)
	{
		CooldownTimerFireball -= DeltaTime;
		if (CooldownTimerFireball < 0.f) CooldownTimerFireball = 0.f;
	}

	// Update Timer Zap (Contoh)
	if (CooldownTimerZap > 0.f)
	{
		CooldownTimerZap -= DeltaTime;
		if (CooldownTimerZap < 0.f) CooldownTimerZap = 0.f;
	}

	if (CooldownTimerHeal > 0.f)
	{
		CooldownTimerHeal -= DeltaTime;
		if (CooldownTimerHeal < 0.f) CooldownTimerHeal = 0.f;
	}

	if (CooldownTimerTimeStop > 0.f)
	{
		CooldownTimerTimeStop -= DeltaTime;
		if (CooldownTimerTimeStop < 0.f) CooldownTimerTimeStop = 0.f;
	}

	if (Attributes && SlashOverlay)
	{
		Attributes->RegenStamina(DeltaTime);
		SlashOverlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
	}
	if (bIsLockedOn && LockedTarget)
	{
		HandleLockOnCamera(DeltaTime);
	}

	if (GetVelocity().Size() == 0.f && ActionState == EActionState::EAS_Unoccupied)
	{
		AFKTimer += DeltaTime; // Jalanlan stopwatch

		// Jika waktu sudah melebihi batas (3 menit) DAN belum masuk mode AFK
		if (AFKTimer >= AFKThreshold && !bIsAFK)
		{
			if (AFKMontage)
			{
				// Mainkan Animasi AFK
				UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
				if (AnimInstance)
				{
					AnimInstance->Montage_Play(AFKMontage);
					// Pastikan montage ini diloop di editor, atau cukup panjang
				}

				bIsAFK = true;
				UE_LOG(LogTemp, Warning, TEXT("Player is AFK! Playing Animation."));
			}
		}
	}
	else
	{
		// Jika karakter bergerak (Velocity > 0) atau melakukan Action lain, reset timer
		ResetAFKTimer();
	}
}

void ASlashCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(FName("MoveForward"), this, &ASlashCharacter::MoveForward);
	PlayerInputComponent->BindAxis(FName("MoveRight"), this, &ASlashCharacter::MoveRight);
	PlayerInputComponent->BindAxis(FName("Turn"), this, &ASlashCharacter::Turn);
	PlayerInputComponent->BindAxis(FName("LookUp"), this, &ASlashCharacter::LookUp);

	PlayerInputComponent->BindAction(FName("Jump"), IE_Pressed, this, &ASlashCharacter::Jump);
	PlayerInputComponent->BindAction(FName("Equip"), IE_Pressed, this, &ASlashCharacter::EkeyPressed);
	PlayerInputComponent->BindAction(FName("Attack"), IE_Pressed, this, &ASlashCharacter::Attack);
	PlayerInputComponent->BindAction(FName("Dodge"), IE_Pressed, this, &ASlashCharacter::Dodge);
	PlayerInputComponent->BindAction(FName("ToggleStatus"), IE_Pressed, this, &ASlashCharacter::ToggleStatusPanel);
	PlayerInputComponent->BindAction(FName("ToggleSkillPopup"), IE_Pressed, this, &ASlashCharacter::ToggleSkillPopup);
	PlayerInputComponent->BindAction(FName("LockOn"), IE_Pressed, this, &ASlashCharacter::ToggleLockOn);
	PlayerInputComponent->BindAxis(FName("ScrollLock"), this, &ASlashCharacter::SwitchLockTarget);
	PlayerInputComponent->BindAction(FName("HealSkill"), IE_Pressed, this, &ASlashCharacter::CastHealSkill);
	PlayerInputComponent->BindAction(FName("FireballSkill"), IE_Pressed, this, &ASlashCharacter::CastFireballSkill);
	PlayerInputComponent->BindAction(FName("ZapSkill"), IE_Pressed, this, &ASlashCharacter::CastZapSkill);
	PlayerInputComponent->BindAction(FName("StopTrapSkill"), IE_Pressed, this, &ASlashCharacter::CastStopTrapSkill);
	PlayerInputComponent->BindAction(FName("Interact"), IE_Pressed, this, &ASlashCharacter::Interact); // <<< Tambahkan ini
	PlayerInputComponent->BindAction(FName("ToggleQuestLog"), IE_Pressed, this, &ASlashCharacter::ToggleQuestLog); // <<< Tambahkan ini
	PlayerInputComponent->BindAction("OpenTutorial", IE_Pressed, this, &ASlashCharacter::ToggleTutorialMenu);
}

void ASlashCharacter::Jump()
{
	if (IsUnoccupied())
	{
		Super::Jump();
	}
}

float ASlashCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// === I-FRAME: Kebal saat sedang Dodge ===
	if (ActionState == EActionState::EAS_Dodge)
	{
		return 0.f; // Abaikan semua damage saat animasi dodge berlangsung
	}

	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (Attributes && IsAlive())
	{
		Attributes->ReceiveDamage(ActualDamage);

		if (SlashOverlay)
		{
			SlashOverlay->SetHealtBarPercent(Attributes->GetHealthPercent());
		}

		// === TAMBAHAN PENTING: CEK KEMATIAN ===
		if (!Attributes->IsAlive()) // Jika darah <= 0
		{
			Die(); // Panggil fungsi mati yang sudah Anda buat sebelumnya
		}
		// ======================================
	}

	return ActualDamage;
}

void ASlashCharacter::GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter)
{
	Super::GetHit_Implementation(ImpactPoint, Hitter);

	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Attributes && Attributes->GetHealthPercent() > 0.f)
	{
		ActionState = EActionState::EAS_HitReaction;
	}

	SetHUDAndStatus();
}

void ASlashCharacter::SetOverlappingItem(AItem* Item)
{
	OverlappingItem = Item;

	// Pastikan Overlay valid
	if (SlashOverlay)
	{
		if (OverlappingItem)
		{
			// CASE 1: END GAME ITEM
			if (OverlappingItem->IsA<AEndGameItem>())
			{
				SlashOverlay->SetInteractionPrompt(FString("Press [F] to Collect Piece ????"), true);
			}
			// CASE 2: SENJATA (WEAPON)
			else if (OverlappingItem->IsA<AWeapon>())
			{
				// Kita bisa ambil nama senjata kalau mau, tapi teks umum juga oke
				SlashOverlay->SetInteractionPrompt(FString("Press [F] to Equip"), true);
			}
		}
		else
		{
			// Jika keluar dari item (Overlap End) -> Kosongkan Teks
			SlashOverlay->SetInteractionPrompt(FString(""), false);
		}
	}
}

void ASlashCharacter::AddSouls(ASoul* Soul)
{
	if (Attributes && SlashOverlay)
	{
		Attributes->AddSouls(Soul->GetSouls());
		SlashOverlay->SetSoul(Attributes->GetSouls());

		AddCollectedItemToSave(Soul);
	}
}

void ASlashCharacter::AddGold(ATreasure* Treasure)
{
	if (Attributes && SlashOverlay)
	{
		Attributes->AddGold(Treasure->GetGold());
		SlashOverlay->SetGold(Attributes->GetGold());

		AddCollectedItemToSave(Treasure);
	}
}

void ASlashCharacter::BindAttributeComponentToOverlay()
{
	if (SlashOverlay && Attributes)
	{
		SlashOverlay->BindToAttributeComponent(Attributes);

		SlashOverlay->UpdateSkillUI();

	}
}

UAttributeComponent* ASlashCharacter::GetAttributeComponent() const
{
	return Attributes;
}

void ASlashCharacter::CastStopTrapSkill()
{
	// 1. Validasi & Cooldown (Sama seperti sebelumnya)
	if (!Attributes) return;
	const FSkillData* TrapSkillData = Attributes->GetSkillData(ESkillType::StopTrap);
	if (!TrapSkillData || TrapSkillData->Level <= 0) return;
	if (Attributes->IsSkillOnCooldown(ESkillType::StopTrap)) return;
	if (ActionState != EActionState::EAS_Unoccupied) return;

	GenerateNoise(1.0f);

	// 2. Start Cooldown & UI Timer (Sama seperti sebelumnya)
	Attributes->SetSkillOnCooldown(ESkillType::StopTrap);
	CooldownTimerTimeStop = TrapSkillData->GetCooldown();

	// 3. JALANKAN ANIMASI (BAGIAN INI YANG DIUPDATE)
	ActionState = EActionState::EAS_CastingSkill;

	// Pastikan di Blueprint nanti "StopTrapMontage" diisi dengan file Montage Gabungan Anda
	if (StopTrapMontage)
	{
		UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		if (AnimInstance)
		{
			AnimInstance->Montage_Play(StopTrapMontage);

			// === PERBAIKAN: SESUAIKAN DENGAN GAMBAR ANDA ===
			// Di gambar nama sectionnya "FastCastingStopTrap"
			AnimInstance->Montage_JumpToSection(FName("FastCastingStopTrap"), StopTrapMontage);
			// ===============================================
		}
	}

	// 4. Logika Mencari Trap (Sama seperti sebelumnya)
	float FreezeDuration = TrapSkillData->GetDuration();
	FVector Start = GetActorLocation();
	float Radius = 1000.0f;

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);
	TArray<AActor*> OutActors;

	bool bHit = UKismetSystemLibrary::SphereOverlapActors(
		this, Start, Radius, ObjectTypes, nullptr, ActorsToIgnore, OutActors
	);

	bool bTrapFound = false;

	if (bHit)
	{
		for (AActor* HitActor : OutActors)
		{
			if (HitActor && HitActor->Implements<UTrapInterface>())
			{
				ITrapInterface* Trap = Cast<ITrapInterface>(HitActor);
				if (Trap)
				{
					Trap->FreezeTrap(FreezeDuration);
					bTrapFound = true;
				}
			}
		}
	}

	if (bTrapFound)
	{
		// Opsional: Mainkan suara atau partikel jika trap ditemukan
		UE_LOG(LogTemp, Warning, TEXT("Trap Frozen!"));
	}
}

void ASlashCharacter::OnStopTrapCastFinished()
{
	UAttributeComponent* Attr = GetAttributeComponent();
	if (!IsValid(Attr)) return;

	const FSkillData* StopTrapSkillData = Attr->GetSkillData(ESkillType::StopTrap);
	if (!StopTrapSkillData || StopTrapSkillData->Level == 0)
	{
		// Reset state kalau data error biar gak stuck
		ActionState = EActionState::EAS_Unoccupied;
		return;
	}

	float Duration = StopTrapSkillData->GetDuration();

	// Broadcast Event (Jika Anda pakai ini di Blueprint)
	if (OnStopTrapActivated.IsBound())
	{
		OnStopTrapActivated.Broadcast(Duration);
		// UE_LOG(LogTemp, Warning, TEXT("Stop Trap Event Broadcasted: %.2f s"), Duration);
	}

	// Reset Action State agar pemain bisa bergerak lagi
	ActionState = EActionState::EAS_Unoccupied;
	UE_LOG(LogTemp, Warning, TEXT("Stop Trap Skill finished. Player should move now."));
}

void ASlashCharacter::OpenSkillUpgradeOverlay()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC)
	{
		ASlashHUD* SlashHUD = Cast<ASlashHUD>(PC->GetHUD());
		if (SlashHUD && SlashHUD->GetSlashOverlay())
		{
			ToggleSkillPopup();
			UE_LOG(LogTemp, Warning, TEXT("SlashCharacter: Requesting Skill Overlay to open."));
		}
	}
}

void ASlashCharacter::BeginPlay()
{
	Super::BeginPlay();

	Tags.Add(FName("EngageableTarget"));

	InitializeSlashOverlay(); // 1. Buat SlashOverlay lebih dulu

	if (Attributes) // ? 2. PASTIKAN SkillMap terisi dulu
	{
		Attributes->InitializeSkills();
		UE_LOG(LogTemp, Warning, TEXT("[BeginPlay] SkillPoint: %d"), Attributes->GetSkillPoints());
	}

	SetHUDAndStatus(); // 3. SlashOverlay sekarang siap

	BindAttributeComponentToOverlay(); // 4. Barulah bind ke Overlay

	if (QuestComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("SlashCharacter: QuestComponent initialized."));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("SlashCharacter: QuestComponent is NULL in BeginPlay!"));
	}

	if (QuestComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("SlashCharacter: QuestComponent initialized."));

		// <<< PENTING: Panggil BindToQuestComponent() di SlashOverlay setelah SlashOverlay diinisialisasi >>>
		APlayerController* PC = GetController<APlayerController>();
		if (PC)
		{
			ASlashHUD* SlashHUD = Cast<ASlashHUD>(PC->GetHUD());
			if (SlashHUD && SlashHUD->GetSlashOverlay())
			{
				SlashHUD->GetSlashOverlay()->BindToQuestComponent(QuestComponent); // Ikat QuestComponent ke Overlay
			}
		}
		// <<<------------------------------------------------------------------------------------------------->>>

		// <<< BARU: Berikan Main Quest awal setelah binding >>>
		FQuestData InitialMQ;
		InitialMQ.QuestID = FName("MQ_AvengeFamily");
		InitialMQ.QuestName = FText::FromString("Find and avenge the family and villagers.");
		InitialMQ.QuestDescription = FText::FromString("My family and villagers were slaughtered by The Crimson Claws. I must seek justice.");
		InitialMQ.bIsMainQuest = true;

		FQuestObjectiveData Obj1;
		Obj1.ObjectiveID = FName("InvestigateArea");
		Obj1.Description = FText::FromString("Explore the outskirts of the city.");
		Obj1.Type = EQuestObjectiveType::GoToLocation;
		// Obj1.TargetLocation = FVector(X, Y, Z); // Jika ada target lokasi awal

		FQuestObjectiveData Obj2;
		Obj2.ObjectiveID = FName("SeekInformation");
		Obj2.Description = FText::FromString("Talk to townsfolk for clues.");
		Obj2.Type = EQuestObjectiveType::TalkToNPC;
		Obj2.NPCTag = FName("Townsfolk"); // Tag untuk NPC yang bisa memberi info

		InitialMQ.Objectives.Add(Obj1);
		InitialMQ.Objectives.Add(Obj2);

		QuestComponent->StartQuest(InitialMQ); // Mulai quest ini secara otomatis
		UE_LOG(LogTemp, Warning, TEXT("SlashCharacter: Initial Main Quest 'MQ_AvengeFamily' started."));
		// <<<----------------------------------------------------->>>
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("SlashCharacter: QuestComponent is NULL in BeginPlay!"));
	}

	USlashGameInstance* SGI = Cast<USlashGameInstance>(GetGameInstance());
	if (SGI)
	{
		if (SGI->bShouldLoadSaveGame)
		{
			// Jika Main Menu bilang "Continue", kita Load Game
			LoadGame();
			UE_LOG(LogTemp, Warning, TEXT("SlashCharacter: GameInstance says LOAD GAME. restoring data..."));

			// Opsional: Reset flag agar respawn tidak error
			// SGI->bShouldLoadSaveGame = false; 
		}
		else
		{
			// Jika Main Menu bilang "New Game", kita biarkan (tidak load apa-apa)
			UE_LOG(LogTemp, Warning, TEXT("SlashCharacter: GameInstance says NEW GAME. Starting fresh."));
		}
	}
	else
	{
		// Fallback jika GameInstance belum di-setting di Project Settings (untuk testing editor)
		// LoadGame(); // Uncomment ini jika ingin selalu load saat testing di editor
		UE_LOG(LogTemp, Warning, TEXT("SlashCharacter: GameInstance is NOT SlashGameInstance (Check Project Settings!)."));
	}

	FTimerHandle TimerHandle;
	GetWorldTimerManager().SetTimer(TimerHandle, this, &ASlashCharacter::ToggleTutorialMenu, 0.1f, false);

	LoadVoiceSettingsOnly();
}

void ASlashCharacter::SetHUDAndStatus()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC)
	{
		ASlashHUD* SlashHUD = Cast<ASlashHUD>(PC->GetHUD());
		if (SlashHUD && SlashHUD->GetSlashOverlay())
		{
			UAttributeComponent* Attribute = GetAttributeComponent(); // Menggunakan getter sekarang
			if (Attribute)
			{
				// Set Level UI seperti sebelumnya
				SlashHUD->GetSlashOverlay()->SetLevelUI(
					Attribute->GetLevel(),
					Attribute->GetRequiredSoulsToLevelUp(),
					Attribute->GetRequiredGoldToLevelUp()
				);

				SlashHUD->GetSlashOverlay()->SetHealtAndMaxHealt(
					Attribute->GetHealth(),
					Attribute->GetMaxHealth()
				);

				SlashHUD->GetSlashOverlay()->StaminaAndMaxStamina(
					Attribute->GetStamina(),
					Attribute->GetMaxStamina()
				);
				SlashHUD->GetSlashOverlay()->SetStaminaRegenText(
					Attribute->GetStaminaRegen()
				);

				// Ini tambahan untuk update UI stat awal (Health, Stamina, dst)
				SlashHUD->GetSlashOverlay()->UpdateStatusUI(Attribute);
			}
		}
	}
}

void ASlashCharacter::ToggleQuestLog()
{
	APlayerController* PC = GetController<APlayerController>();
	if (PC)
	{
		ASlashHUD* SlashHUD = Cast<ASlashHUD>(PC->GetHUD());
		if (SlashHUD && SlashHUD->GetSlashOverlay())
		{
			SlashHUD->GetSlashOverlay()->ToggleQuestPanelVisibility();
			UE_LOG(LogTemp, Warning, TEXT("SlashCharacter: Toggle Quest Log button pressed."));
		}
	}
}

void ASlashCharacter::SetSkillWidgetUI()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayerController ditemukan"));

		ASlashHUD* SlashHUD = Cast<ASlashHUD>(PC->GetHUD());
		if (SlashHUD)
		{
			UE_LOG(LogTemp, Warning, TEXT("HUD ditemukan"));

			if (SlashHUD->GetSlashOverlay())
			{
				UE_LOG(LogTemp, Warning, TEXT("SlashOverlay ditemukan, memanggil UpdateSkillUI()"));
				SlashHUD->GetSlashOverlay()->UpdateSkillUI();
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("SlashOverlay NULL!"));
			}
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("SlashHUD NULL!"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("PlayerController NULL!"));
	}
}

void ASlashCharacter::DestroyHealEffect()
{
	if (IsValid(CurrentHealEffectComponent))
	{
		CurrentHealEffectComponent->DestroyComponent(); // Hancurkan komponen efek
		CurrentHealEffectComponent = nullptr; // Set ke nullptr agar tidak ada dangling pointer
		UE_LOG(LogTemp, Warning, TEXT("Heal Effect destroyed after 3 seconds."));
	}
}

void ASlashCharacter::AddActivatedTrigger(FName TriggerID)
{
	ActivatedTriggersList.AddUnique(TriggerID);
}

void ASlashCharacter::SetStoryItemCollected()
{
	// 1. Tambahkan Tag ke Memory (Inventory Sementara)
	// Pastikan tagnya "StoryCore", sama persis dengan yang kita cek di LoadGame
	HeldItemTags.AddUnique(FName("StoryCore"));

	// 2. AUTO SAVE DETIK ITU JUGA
	SaveGame();

	UE_LOG(LogTemp, Warning, TEXT("Story Core Collected! Game Saved."));
}

void ASlashCharacter::SaveGame()
{
	// 1. Buat Instance Save Baru
	USlashSaveGame* SaveGameInstance = Cast<USlashSaveGame>(UGameplayStatics::CreateSaveGameObject(USlashSaveGame::StaticClass()));
	if (!SaveGameInstance) return;

	// 2. Save Stats & Skills (Bagian ini sudah benar punya Anda)
	if (Attributes)
	{
		SaveGameInstance->PlayerHealth = Attributes->GetHealth();
		SaveGameInstance->PlayerMaxHealth = Attributes->GetMaxHealth();
		SaveGameInstance->PlayerStamina = Attributes->GetStamina();
		SaveGameInstance->Gold = Attributes->GetGold();
		SaveGameInstance->Souls = Attributes->GetSouls();
		SaveGameInstance->PlayerLevel = Attributes->GetLevel();
		SaveGameInstance->SkillPoints = Attributes->GetSkillPoints();

		SaveGameInstance->PlayerMaxStamina = Attributes->GetMaxStamina();
		SaveGameInstance->PlayerStaminaRegen = Attributes->GetStaminaRegen();
		SaveGameInstance->RequiredGoldToLevelUp = Attributes->GetRequiredGoldToLevelUp();
		SaveGameInstance->RequiredSoulsToLevelUp = Attributes->GetRequiredSoulsToLevelUp();

		for (const auto& Pair : Attributes->Skills)
		{
			SaveGameInstance->SavedSkillLevels.Add(Pair.Key, Pair.Value.Level);
		}
	}

	UVoiceCommandComponent* VoiceComp = FindComponentByClass<UVoiceCommandComponent>();
	if (VoiceComp)
	{
		SaveGameInstance->SavedMicSensitivity = VoiceComp->MicSensitivity;
		// Kita butuh getter index mic di Component kalau mau simpan indexnya juga
		// SaveGameInstance->SavedMicIndex = VoiceComp->GetCurrentMicIndex(); 
	}

	// 3. Save Quests (Bagian ini sudah benar punya Anda)
	if (QuestComponent)
	{
		SaveGameInstance->ActiveQuests = QuestComponent->GetActiveQuests();
	}

	// ==================================================================================
	// 4. BAGIAN YANG HILANG: SAVE DATA SENJATA & ITEM (Tolong perhatikan ini!)
	// ==================================================================================

	// A. Simpan Class Senjata yang sedang dipegang
	if (EquippedWeapon)
	{
		SaveGameInstance->CurrentWeaponClass = EquippedWeapon->GetClass();
	}
	else
	{
		SaveGameInstance->CurrentWeaponClass = nullptr;
	}

	SaveGameInstance->CollectedItemTags = HeldItemTags;

	SaveGameInstance->DefeatedBosses = DefeatedBossesList;

	SaveGameInstance->TriggeredAreaIDs = ActivatedTriggersList;

	SaveGameInstance->MageBossDeathLocation = BossDeathLocation;

	// B. Simpan Daftar Item yang Sudah Diambil (CollectedItemTags)
	// PENTING: Kita harus load dulu save lama untuk mengambil list item yang sudah diambil sebelumnya.
	// Kalau tidak, list-nya akan kosong lagi dan item starter akan muncul lagi.
	//if (UGameplayStatics::DoesSaveGameExist("DefaultSaveSlot", 0))
	//{
	//	USlashSaveGame* OldSave = Cast<USlashSaveGame>(UGameplayStatics::LoadGameFromSlot("DefaultSaveSlot", 0));
	//	if (OldSave)
	//	{
	//		// Salin data item dari save lama ke save baru yang mau kita tulis
	//		SaveGameInstance->CollectedItemTags = OldSave->CollectedItemTags;
	//	}
	//}
	// ==================================================================================

	// 5. Save Location
	SaveGameInstance->LastCheckpointLocation = GetActorLocation();
	SaveGameInstance->bHasCheckpoint = true;

	// 6. Tulis ke Disk
	UGameplayStatics::SaveGameToSlot(SaveGameInstance, "DefaultSaveSlot", 0);

	if (SlashOverlay)
	{
		// Panggil fungsi yang baru kita buat di Overlay
		SlashOverlay->ShowGameSavedNotification();
	}

	UE_LOG(LogTemp, Warning, TEXT("Game Saved! Location: %s | Level: %d"), *GetActorLocation().ToString(), SaveGameInstance->PlayerLevel);
}

void ASlashCharacter::LoadGame()
{
	if (!UGameplayStatics::DoesSaveGameExist("DefaultSaveSlot", 0)) return;

	USlashSaveGame* LoadedGame = Cast<USlashSaveGame>(UGameplayStatics::LoadGameFromSlot("DefaultSaveSlot", 0));
	if (!LoadedGame) return;

	// === [CRASH FIX] Reset state karakter dari kondisi Dead sebelum operasi apapun ===
	// Tanpa ini, attach weapon ke mesh yang sedang ragdoll/dead bisa menyebabkan crash
	ActionState = EActionState::EAS_Unoccupied;
	if (GetMesh())
	{
		GetMesh()->SetSimulatePhysics(false);
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	// Re-enable input yang dimatikan saat mati
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		EnableInput(PC);
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
	}
	// =============================================================================

	HeldItemTags = LoadedGame->CollectedItemTags;

	if (Attributes)
	{
		// Restore Basic Stats
		Attributes->SetHealth(LoadedGame->PlayerHealth);
		Attributes->SetMaxHealth(LoadedGame->PlayerMaxHealth);
		Attributes->SetStamina(LoadedGame->PlayerStamina);
		Attributes->SetGold(LoadedGame->Gold);
		Attributes->SetSouls(LoadedGame->Souls);
		Attributes->SetLevel(LoadedGame->PlayerLevel);
		Attributes->SetSkillPoints(LoadedGame->SkillPoints);

		// === PERBAIKAN 1: Restore Stat Lanjutan ===
		Attributes->SetMaxStamina(LoadedGame->PlayerMaxStamina);
		Attributes->SetStaminaRegen(LoadedGame->PlayerStaminaRegen);
		Attributes->SetRequiredGoldToLevelUp(LoadedGame->RequiredGoldToLevelUp);
		Attributes->SetRequiredSoulsToLevelUp(LoadedGame->RequiredSoulsToLevelUp);
		// ==========================================

		// Restore Skills
		for (const auto& Pair : LoadedGame->SavedSkillLevels)
		{
			if (Attributes->Skills.Contains(Pair.Key))
			{
				Attributes->Skills[Pair.Key].Level = Pair.Value;
			}
		}
	}

	UVoiceCommandComponent* VoiceComp = FindComponentByClass<UVoiceCommandComponent>();
	if (VoiceComp && LoadedGame)
	{
		// 1. Restore Sensitivity (Ini aman, angka doang)
		VoiceComp->MicSensitivity = LoadedGame->SavedMicSensitivity;

		// 2. Restore Pilihan Mic (INI YANG BAHAYA)
		int32 SavedIndex = LoadedGame->SavedMicIndex;

		// Ambil jumlah mic yang tercolok SAAT INI (Realtime)
		int32 CurrentTotalMics = VoiceComp->GetNumMicrophones();

		// LOGIKA PENGAMAN:
		// Jika Index yang disimpan lebih besar atau sama dengan jumlah mic yang ada,
		// Artinya mic itu sudah dicabut / hilang.
		if (SavedIndex >= CurrentTotalMics || SavedIndex < 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("Mic Lama Hilang! Reset ke Default (0)."));
			SavedIndex = 0; // Fallback ke Mic Utama
		}

		// Baru kita terapkan
		VoiceComp->ChangeInputDevice(SavedIndex);
	}

	// --- BAGIAN LOAD SENJATA ---
	// 1. Hancurkan senjata lama jika ada
	// Pakai IsValid() bukan hanya null check untuk tangkap actor yang sudah pending kill
	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->Destroy();
		EquippedWeapon = nullptr;
	}

	// 2. Spawn Senjata dari Save Data
	if (LoadedGame->CurrentWeaponClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = this;

		AWeapon* NewWeapon = GetWorld()->SpawnActor<AWeapon>(
			LoadedGame->CurrentWeaponClass,
			GetActorLocation(),
			GetActorRotation(),
			SpawnParams
		);

		if (NewWeapon)
		{
			EquipWeapon(NewWeapon);

			// Restore Inventory State
			CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
		}
	}

	if (QuestComponent)
	{
		QuestComponent->RestoreQuestData(LoadedGame->ActiveQuests, LoadedGame->CompletedQuestIDs);
	}

	if (LoadedGame)
	{
		BossDeathLocation = LoadedGame->MageBossDeathLocation;
	}

	DefeatedBossesList = LoadedGame->DefeatedBosses;

	ActivatedTriggersList = LoadedGame->TriggeredAreaIDs;

	HeldItemTags = LoadedGame->CollectedItemTags;

	// 2. Cek apakah MageBoss sudah dikalahkan?
	if (DefeatedBossesList.Contains(FName("Boss_Mage")))
	{
		// A. HANCURKAN BOSS DI WORLD
		TArray<AActor*> FoundBosses;
		UGameplayStatics::GetAllActorsWithTag(this, FName("Boss_Mage"), FoundBosses);

		for (AActor* Boss : FoundBosses)
		{
			if (Boss)
			{
				Boss->Destroy();
				UE_LOG(LogTemp, Warning, TEXT("LoadGame: Boss DESTROYED because already defeated."));
			}
		}

		// B. UPDATE UI JADI 'FREE ROAM' (Pakai fungsi baru kita)
		// Kita gunakan Timer kecil biar aman (tunggu UI siap)
		FTimerHandle UIUpdateTimer;
		GetWorldTimerManager().SetTimer(UIUpdateTimer, FTimerDelegate::CreateLambda([this]()
			{
				if (SlashOverlay)
				{
					// Panggil fungsi yang baru kita buat di Tahap 1
					SlashOverlay->SetQuestText(
						FString("Chapter 1 Completed"),
						FString("Free to Explore")
					);
				}
			}), 0.5f, false);

		bool bStoryItemCollected = HeldItemTags.Contains(FName("StoryCore"));

		if (StoryItemClass && !bStoryItemCollected)
		{
			// Jika Boss Mati TAPI Item belum diambil -> SPAWN ITEM MANUAL
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

			// Gunakan lokasi boss mati yang sudah di-load (naikkan Z dikit biar gak tembus tanah)
			FVector SpawnLoc = BossDeathLocation;
			if (SpawnLoc.IsZero()) SpawnLoc = GetActorLocation(); // Fallback ke posisi player jika 0
			SpawnLoc.Z += -50.f;

			GetWorld()->SpawnActor<AActor>(StoryItemClass, SpawnLoc, FRotator::ZeroRotator, SpawnParams);

			UE_LOG(LogTemp, Warning, TEXT("LoadGame: Boss dead but item NOT collected. RESPAWNED ITEM."));
		}
	}

	// === PERBAIKAN 3: Masalah Lokasi (Force Teleport) ===
	if (LoadedGame->bHasCheckpoint)
	{
		// Tambahkan offset Z sedikit biar gak nyangkut di tanah
		FVector LoadLoc = LoadedGame->LastCheckpointLocation;
		LoadLoc.Z += 10.0f;

		// Gunakan TeleportPhysics agar collision dihitung ulang dengan benar
		SetActorLocation(LoadLoc, false, nullptr, ETeleportType::TeleportPhysics);
		SetActorRotation(FRotator::ZeroRotator);
	}

	// === PERBAIKAN 2: Masalah UI (Force Update HUD) ===

	// [CRASH FIX] Pastikan SlashOverlay visible dulu sebelum update
	// SlashOverlay disembunyikan saat GameOver widget muncul, harus dikembalikan!
	if (SlashOverlay)
	{
		SlashOverlay->SetVisibility(ESlateVisibility::Visible);
	}

	// Kita panggil fungsi ini AGAR UI LANGSUNG BERUBAH tanpa harus tekan 'I'
	SetHUDAndStatus();

	// Pastikan Overlay Bar (Merah/Kuning) juga update
	if (SlashOverlay && Attributes)
	{
		SlashOverlay->SetHealtBarPercent(Attributes->GetHealthPercent());
		SlashOverlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
		SlashOverlay->SetGold(Attributes->GetGold());
		SlashOverlay->SetSoul(Attributes->GetSouls());
	}
	// ==================================================

	UE_LOG(LogTemp, Warning, TEXT("Game Loaded! Data restored."));
}

void ASlashCharacter::AddCollectedItemToSave(AItem* Item)
{
	if (!Item || Item->GetItemTag() == NAME_None) return;

	// HANYA Update Ingatan Sementara (RAM)
	// Jangan panggil SaveGameToSlot di sini!
	HeldItemTags.AddUnique(Item->GetItemTag());

	UE_LOG(LogTemp, Warning, TEXT("Item %s added to Temporary Memory (Not saved to disk yet)."), *Item->GetItemTag().ToString());
}

void ASlashCharacter::ResetAFKTimer()
{
	AFKTimer = 0.f;

	if (bIsAFK)
	{
		// Jika sebelumnya AFK, hentikan animasinya
		UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		if (AnimInstance && AFKMontage)
		{
			AnimInstance->Montage_Stop(0.2f, AFKMontage);
		}
		bIsAFK = false;
		UE_LOG(LogTemp, Warning, TEXT("Welcome back! AFK Ended."));
	}
}

void ASlashCharacter::MoveForward(float Value)
{
	if (ActionState != EActionState::EAS_Unoccupied) return;
	if (Controller && (Value != 0.f))
	{
		// Find out which way is forward
		const FRotator ControlRotation = GetControlRotation();
		const FRotator YawRotation(0.f, ControlRotation.Yaw, 0.f);

		const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		AddMovementInput(Direction, Value);
	}

	if (FMath::Abs(Value) > 0.f)
	{
		ResetAFKTimer();
	}
}

void ASlashCharacter::MoveRight(float Value)
{
	if (ActionState != EActionState::EAS_Unoccupied) return;
	if (Controller && (Value != 0.f))
	{
		// Find out which way is right
		const FRotator ControlRotation = GetControlRotation();
		const FRotator YawRotation(0.f, ControlRotation.Yaw, 0.f);

		const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
		AddMovementInput(Direction, Value);
	}

	if (FMath::Abs(Value) > 0.f)
	{
		ResetAFKTimer();
	}
}

void ASlashCharacter::Turn(float Value)
{
	AddControllerYawInput(Value);

	if (FMath::Abs(Value) > 0.f)
	{
		ResetAFKTimer();
	}
}

void ASlashCharacter::LookUp(float Value)
{
	AddControllerPitchInput(Value);

	if (FMath::Abs(Value) > 0.f)
	{
		ResetAFKTimer();
	}
}

void ASlashCharacter::EkeyPressed()
{
	if (CanDisarm())
	{
		Disarm();
	}
	else if (CanArm())
	{
		Arm();
	}
}

void ASlashCharacter::Attack()
{
	// CEK: Apakah Input Move sedang di-ignore? (Artinya sedang Freeze Mode)
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC && PC->IsMoveInputIgnored())
	{
		return; // STOP! Jangan nyerang.
	}

	Super::Attack();

	if (CanAttack())
	{
		PlayAttackMontage();
		ActionState = EActionState::EAS_Attacking;

		GenerateNoise(1.0f); // Suara keras (1.0)
	}
	
}

void ASlashCharacter::Dodge()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC && PC->IsMoveInputIgnored()) return;

	if (IsOccupied() || !HasEnoughStamina()) return;
	PlayDodgeMontage();
	ActionState = EActionState::EAS_Dodge;
	if (Attributes && SlashOverlay)
	{
		Attributes->UseStamina(Attributes->GetDodgeCost());
		SlashOverlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
		GenerateNoise(1.0f);
	}

	// === Mulai efek berkedip (i-frame visual) ===
	// BlinkMesh dipanggil setiap 0.1 detik selama dodge berlangsung
	GetWorldTimerManager().SetTimer(
		DodgeBlinkTimer,
		this,
		&ASlashCharacter::BlinkMesh,
		0.1f,   // interval kedip (detik)
		true    // looping
	);
}

void ASlashCharacter::Interact()
{
	// 1. CEK UI POPUP SKILL/STATUS (Prioritas Utama - Tutup Menu dulu kalau terbuka)
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC)
	{
		ASlashHUD* SlashHUD = Cast<ASlashHUD>(PC->GetHUD());
		if (SlashHUD && SlashHUD->GetSlashOverlay())
		{
			// Cek apakah Skill Popup sedang terbuka?
			// (Sesuaikan dengan logika ToggleSkillPopup Anda yang sebenarnya)
			/* if (SlashHUD->GetSlashOverlay()->IsSkillPopupVisible())
			{
				ToggleSkillPopup();
				return;
			}
			*/
		}
	}

	// 2. CEK NPC (DIALOGUE) - Prioritas Kedua
	if (OverlappingInteractableActor)
	{
		UDialogueComponent* DialogueComp = OverlappingInteractableActor->FindComponentByClass<UDialogueComponent>();
		if (DialogueComp)
		{
			// SAAT DIALOG DIMULAI -> SEMBUNYIKAN PROMPT "Press F"
			if (SlashOverlay)
			{
				SlashOverlay->SetInteractionPrompt("", false);
			}

			// Lanjutkan Dialog
			if (DialogueComp->IsDialogueActive())
			{
				// Logika Advance Dialogue
				const FDialogueSequence& CurrentSequence = DialogueComp->GetCurrentDialogueSequence();
				int32 CurrentLineIdx = DialogueComp->GetCurrentLineIndex();

				// Cek agar tidak skip pilihan (Choice)
				if (CurrentSequence.DialogueLines.IsValidIndex(CurrentLineIdx) &&
					CurrentSequence.DialogueLines[CurrentLineIdx].Type != EDialogueType::ChoiceDialogue)
				{
					DialogueComp->AdvanceDialogue();
				}
			}
			else
			{
				// Mulai Dialog Baru
				DialogueComp->StartDialogue(NAME_None);
				if (SlashOverlay) SlashOverlay->BindToDialogueComponent(DialogueComp);
			}
			return; // Stop disini, jangan ambil item kalau lagi ngobrol
		}
	}

	// 3. CEK ITEM / WEAPON / BONFIRE
	if (OverlappingItem)
	{
		// A. Jika END GAME ITEM (Story Core)
		if (AEndGameItem* EndItem = Cast<AEndGameItem>(OverlappingItem))
		{
			EndItem->InteractWithItem();
			// Tidak perlu SetOverlappingItem(nullptr) karena itemnya nanti disable sendiri
		}

		// B. Jika SENJATA -> Panggil fungsi Character (BUKAN Weapon->Equip langsung)
		else if (AWeapon* Weapon = Cast<AWeapon>(OverlappingItem))
		{
			// INI PERBAIKAN BUGNYA:
			// Panggil EquipWeapon punya Character agar CharacterState berubah jadi Equipped!
			EquipWeapon(Weapon);
		}

		// C. Jika SAVE POINT (Bonfire)
		else if (OverlappingItem->ActorHasTag(FName("LostGrace")))
		{
			SaveGame();
			// Opsional: Mainkan suara/efek
		}

		// Sembunyikan UI Prompt setelah interaksi sukses
		if (SlashOverlay)
		{
			// Asumsi Anda punya fungsi ini di Overlay untuk mematikan teks
			// Atau gunakan SetInstructionText("") sesuai implementasi Overlay Anda
			SlashOverlay->SetInteractionPrompt("", false);
		}
	}
}

void ASlashCharacter::EquipWeapon(AWeapon* Weapon)
{
	Weapon->Equip(GetMesh(), FName("RightHandSocket"), this, this);
	CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
	OverlappingItem = nullptr;
	EquippedWeapon = Weapon;

	AddCollectedItemToSave(Weapon);
}

void ASlashCharacter::AttackEnd()
{
	ActionState = EActionState::EAS_Unoccupied;
}

void ASlashCharacter::DodgeEnd()
{
	Super::DodgeEnd();

	ActionState = EActionState::EAS_Unoccupied;

	// === Hentikan efek berkedip & pastikan semua komponen terlihat kembali ===
	GetWorldTimerManager().ClearTimer(DodgeBlinkTimer);
	if (GetMesh()) GetMesh()->SetVisibility(true);
	if (Hair) Hair->SetVisibility(true);
	if (Eyebrows) Eyebrows->SetVisibility(true);
}

bool ASlashCharacter::CanAttack()
{
	return 
		ActionState == EActionState::EAS_Unoccupied &&
		CharacterState != ECharacterState::ECS_Unequipped;
}

bool ASlashCharacter::CanDisarm()
{
	return ActionState == EActionState::EAS_Unoccupied && 
		CharacterState != ECharacterState::ECS_Unequipped;
}

bool ASlashCharacter::CanArm()
{
	return ActionState == EActionState::EAS_Unoccupied &&
		CharacterState == ECharacterState::ECS_Unequipped &&
		EquippedWeapon;
}

void ASlashCharacter::Disarm()
{
	PlayEquipMontage(FName("Unequip"));
	CharacterState = ECharacterState::ECS_Unequipped;
	ActionState = EActionState::EAS_EquippingWeapon;
}

void ASlashCharacter::Arm()
{
	PlayEquipMontage(FName("Equip"));
	CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
	ActionState = EActionState::EAS_EquippingWeapon;
}

void ASlashCharacter::AttachWeaponToBack()
{
	if (EquippedWeapon)
	{
		EquippedWeapon->AttachMeshToSocket(GetMesh(), FName("SpineSocket"));
	}
}

void ASlashCharacter::AttachWeaponToHand()
{
	if (EquippedWeapon)
	{
		EquippedWeapon->AttachMeshToSocket(GetMesh(), FName("RightHandSocket"));
	}
}

void ASlashCharacter::PlayEquipMontage(const FName& SectionName)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && EquipMontage)
	{
		AnimInstance->Montage_Play(EquipMontage);
		AnimInstance->Montage_JumpToSection(SectionName, EquipMontage);
	}
}

void ASlashCharacter::Die_Implementation()
{
	Super::Die_Implementation();

	ActionState = EActionState::EAS_Dead;
	DisableMeshCollision();

	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		DisableInput(PlayerController);
	}

	// 2. Mulai Timer (Misal 3 detik sesuai panjang animasi mati)
	FTimerHandle GameOverTimer;
	GetWorld()->GetTimerManager().SetTimer(GameOverTimer, this, &ASlashCharacter::GameOverFinished, 3.0f, false);
}

bool ASlashCharacter::HasEnoughStamina()
{
	return Attributes && Attributes->GetStamina() > Attributes->GetDodgeCost();
}

bool ASlashCharacter::IsOccupied()
{
	return ActionState != EActionState::EAS_Unoccupied;
}

AActor* ASlashCharacter::FindNearestEnemy()
{
	AActor* NearestEnemy = nullptr;
	float NearestDistance = TNumericLimits<float>::Max();

	for (TActorIterator<AEnemy> It(GetWorld()); It; ++It)
	{
		AEnemy* Enemy = *It;
		if (Enemy && !Enemy->IsPendingKillPending() && !Enemy->IsDead())
		{
			const float Distance = FVector::Dist(Enemy->GetActorLocation(), GetActorLocation());
			if (Distance < NearestDistance)
			{
				NearestDistance = Distance;
				NearestEnemy = Enemy;
			}
		}
	}

	return NearestEnemy;
}

void ASlashCharacter::FinishEquipping()
{
	ActionState = EActionState::EAS_Unoccupied;
}

void ASlashCharacter::HitReactEnd()
{
	ActionState = EActionState::EAS_Unoccupied;
}

void ASlashCharacter::CastHealSkill()
{
	UAttributeComponent* Attr = GetAttributeComponent();
	if (!IsValid(Attr)) return;

	const FSkillData* HealSkillData = Attr->GetSkillData(ESkillType::Heal);

	if (!HealSkillData || HealSkillData->Level == 0) return;

	if (Attr->IsSkillOnCooldown(ESkillType::Heal)) return;

	if (ActionState != EActionState::EAS_Unoccupied) return;

	// === [PENTING] START COOLDOWN SEKARANG ===
	Attr->SetSkillOnCooldown(ESkillType::Heal);
	CooldownTimerHeal = HealSkillData->GetCooldown();
	// =========================================

	GenerateNoise(0.5f);

	ActionState = EActionState::EAS_CastingSkill;

	if (HealMontage)
	{
		UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		if (AnimInstance)
		{
			AnimInstance->Montage_Play(HealMontage);
			AnimInstance->Montage_JumpToSection(FName("FastCasting"), HealMontage);
		}
	}
}

void ASlashCharacter::OnCharacterCapsuleOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Hindari overlap diri sendiri
	if (OtherActor == this) return;

	FString PromptText = "";
	bool bShowPrompt = false;

	// --- LOGIKA DETEKSI PRIORITAS ---

	// 1. CEK NPC (DIALOGUE) -> Press [F]
	// Kita cek komponen dialog dulu
	UDialogueComponent* DialogueComp = OtherActor->FindComponentByClass<UDialogueComponent>();
	if (DialogueComp)
	{
		SetOverlappingInteractableActor(OtherActor);
		PromptText = "Press [F] To Interact";
		bShowPrompt = true;
	}
	// 2. CEK LOST GRACE (TAG) - Cek ini sebelum cast ke Weapon biar aman
	else if (OtherActor->ActorHasTag(FName("LostGrace")))
	{
		SetOverlappingItem(Cast<AItem>(OtherActor));
		PromptText = "Press [F] To Rest";
		bShowPrompt = true;

		// Debugging Log
		UE_LOG(LogTemp, Warning, TEXT("Lost Grace Detected!"));
	}
	// 3. CEK SENJATA (WEAPON)
	// Pastikan #include "Items/Weapons/Weapon.h" ada!
	else if (OtherActor->IsA(AWeapon::StaticClass()))
	{
		SetOverlappingItem(Cast<AItem>(OtherActor));
		PromptText = "Press [E] To Equip";
		bShowPrompt = true;

		// Debugging Log
		UE_LOG(LogTemp, Warning, TEXT("Weapon Detected!"));
	}
	// 4. CEK ITEM LAIN (Untuk Debugging saja, bisa dihapus nanti)
	else if (OtherActor->IsA(AItem::StaticClass()))
	{
		// Jika masuk sini berarti dia Item TAPI bukan Weapon dan bukan LostGrace
		UE_LOG(LogTemp, Warning, TEXT("Detected generic Item: %s"), *OtherActor->GetName());
	}

	// --- TAMPILKAN UI ---
	if (bShowPrompt && SlashOverlay)
	{
		SlashOverlay->SetInteractionPrompt(PromptText, true);
	}
}

void ASlashCharacter::OnCharacterCapsuleOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	// 1. Jika yang ditinggalkan adalah NPC
	if (OtherActor == OverlappingInteractableActor)
	{
		SetOverlappingInteractableActor(nullptr);
	}

	// 2. Jika yang ditinggalkan adalah Item/Senjata/Bonfire
	if (OtherActor == OverlappingItem)
	{
		SetOverlappingItem(nullptr);
	}

	// --- SEMBUNYIKAN UI (PENTING) ---
	// Keluar dari area apapun, hilangkan teks "Press F/E"
	if (SlashOverlay)
	{
		SlashOverlay->SetInteractionPrompt("", false);
	}
}

void ASlashCharacter::ToggleTutorialMenu()
{
	if (!TutorialWidgetClass) return;

	if (!TutorialWidget)
	{
		TutorialWidget = CreateWidget<UUserWidget>(GetWorld(), TutorialWidgetClass);
	}

	if (TutorialWidget)
	{
		bool bIsVisible = TutorialWidget->IsInViewport();

		if (bIsVisible)
		{
			// MENUTUP
			TutorialWidget->RemoveFromParent();

			// Resume Game Total
			SetUIMode(false, false, nullptr);
		}
		else
		{
			// MEMBUKA
			CloseAllPopups(); // Tutup UI lain dulu
			TutorialWidget->AddToViewport();

			// Buka Menu + PAUSE GAME (True)
			SetUIMode(true, true, TutorialWidget);

			if (OpenTutorialSound) UGameplayStatics::PlaySound2D(this, OpenTutorialSound);
		}
	}
}

void ASlashCharacter::AddDefeatedBoss(FName BossTag)
{
	if (BossTag != NAME_None)
	{
		DefeatedBossesList.AddUnique(BossTag);

		if (BossTag == FName("Boss_Mage"))
		{
			if (SlashOverlay)
			{
				SlashOverlay->SetQuestText(
					FString("Chapter 1 Completed"),
					FString("Free to Explore")
				);
			}
		}
	}
}

bool ASlashCharacter::IsBossDefeated(FName BossTag) const
{
	return DefeatedBossesList.Contains(BossTag);
}

bool ASlashCharacter::TryUpgradeWeapon()
{
	if (!EquippedWeapon || !Attributes) return false;

	int32 Cost = GetUpgradeCostWeapon();

	// Cek apakah Gold cukup?
	if (Attributes->GetGold() >= Cost)
	{
		// Bayar
		Attributes->AddGold(-Cost);

		// Upgrade
		int32 NewLevel = EquippedWeapon->GetWeaponLevel() + 1;
		EquippedWeapon->SetWeaponLevel(NewLevel);

		// Update UI Gold
		if (SlashOverlay) SlashOverlay->SetGold(Attributes->GetGold());

		// --- HAPUS ATAU KOMENTARI BARIS INI ---
		// SaveGame(); // <--- JANGAN SAVE DI SINI
		// --------------------------------------

		UE_LOG(LogTemp, Warning, TEXT("Weapon Upgraded to +%d!"), NewLevel);
		return true;
	}

	UE_LOG(LogTemp, Warning, TEXT("Not enough Gold!"));
	return false;
}

int32 ASlashCharacter::GetUpgradeCostWeapon() const
{
	if (!EquippedWeapon) return 0;
	int32 NextLevel = EquippedWeapon->GetWeaponLevel() + 1;
	// Rumus Biaya: 100 * Level^1.5 (Bisa disesuaikan)
	return FMath::RoundToInt(100.f * FMath::Pow((float)NextLevel, 1.5f));
}

void ASlashCharacter::SaveVoiceSettingsOnly()
{
	// 1. Buat Instance Save Game Baru
	// (Kita pakai class USlashSaveGame yang sama, tapi isinya nanti cuma settingan doang)
	USlashSaveGame* SettingsSave = Cast<USlashSaveGame>(UGameplayStatics::CreateSaveGameObject(USlashSaveGame::StaticClass()));

	UVoiceCommandComponent* VoiceComp = FindComponentByClass<UVoiceCommandComponent>();
	if (SettingsSave && VoiceComp)
	{
		// 2. Hanya Isi Data Voice
		SettingsSave->SavedMicSensitivity = VoiceComp->MicSensitivity;
		SettingsSave->SavedMicIndex = VoiceComp->CurrentDeviceIndex; // Pastikan variabel ini public di VoiceComponent

		// 3. SIMPAN KE SLOT KHUSUS "GlobalOptions"
		// Jangan pakai SlotName dinamis karakter. Pakai nama tetap agar berlaku global.
		UGameplayStatics::SaveGameToSlot(SettingsSave, TEXT("GlobalOptions"), 0);

		UE_LOG(LogTemp, Warning, TEXT("--- SETTINGS SAVED to GlobalOptions ---"));
	}
}

void ASlashCharacter::LoadVoiceSettingsOnly()
{
	// 1. Cek apakah ada file save settingan?
	if (UGameplayStatics::DoesSaveGameExist(TEXT("GlobalOptions"), 0))
	{
		// 2. Load dari Slot "GlobalOptions"
		USlashSaveGame* LoadedSettings = Cast<USlashSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("GlobalOptions"), 0));

		UVoiceCommandComponent* VoiceComp = FindComponentByClass<UVoiceCommandComponent>();
		if (LoadedSettings && VoiceComp)
		{
			// 3. Terapkan Settingan
			VoiceComp->MicSensitivity = LoadedSettings->SavedMicSensitivity;

			// Logika Pengaman Mic Hilang (Watchdog) yang tadi kita bahas
			int32 SavedIdx = LoadedSettings->SavedMicIndex;
			int32 TotalMics = VoiceComp->GetNumMicrophones();

			if (SavedIdx >= TotalMics || SavedIdx < 0) SavedIdx = 0; // Reset jika mic hilang

			VoiceComp->ChangeInputDevice(SavedIdx);

			UE_LOG(LogTemp, Warning, TEXT("--- SETTINGS LOADED from GlobalOptions ---"));
		}
	}
}

void ASlashCharacter::OnHealCastFinished()
{
	UE_LOG(LogTemp, Warning, TEXT("OnHealCastFinished: Function entered!"));

	UAttributeComponent* Attr = GetAttributeComponent();
	if (!IsValid(Attr))
	{
		UE_LOG(LogTemp, Error, TEXT("OnHealCastFinished: Attributes Component is NULL!"));
		ActionState = EActionState::EAS_Unoccupied;
		return;
	}

	const FSkillData* HealSkillData = Attr->GetSkillData(ESkillType::Heal);
	if (!HealSkillData || HealSkillData->Level == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("OnHealCastFinished: Heal Skill Data is NULL or not unlocked!"));
		ActionState = EActionState::EAS_Unoccupied;
		return;
	}

	// === DEBUG LOG UNTUK LEVEL DAN HEAL PERCENTAGE ===
	UE_LOG(LogTemp, Warning, TEXT("Heal Skill Level: %d"), HealSkillData->Level);
	if (HealSkillData->HealPercentLevels.IsValidIndex(HealSkillData->Level - 1))
	{
		UE_LOG(LogTemp, Warning, TEXT("HealPercentage for current level: %.2f"), HealSkillData->HealPercentLevels[HealSkillData->Level - 1]);
	}
	else {
		UE_LOG(LogTemp, Warning, TEXT("HealPercentLevels index out of bounds for level: %d"), HealSkillData->Level);
	}
	// ================================================

	float HealPercentage = 0.f;
	if (HealSkillData->HealPercentLevels.IsValidIndex(HealSkillData->Level - 1))
	{
		HealPercentage = HealSkillData->HealPercentLevels[HealSkillData->Level - 1];
	}

	// Lakukan pemulihan HP
	if (HealPercentage > 0.f)
	{
		float AmountToHeal = Attr->GetMaxHealth() * (HealPercentage / 100.f);
		// === DEBUG LOG JUMLAH HEAL ===
		UE_LOG(LogTemp, Warning, TEXT("Healing for: %.2f HP"), AmountToHeal);
		// ============================
		Attr->ReceiveDamage(-AmountToHeal); // Gunakan ReceiveDamage dengan nilai negatif untuk heal
		SlashOverlay->SetHealtBarPercent(Attr->GetHealthPercent()); // Update UI Health Bar
		SlashOverlay->SetHealtAndMaxHealt(Attr->GetHealth(), Attr->GetMaxHealth()); // Update UI Health Text
		UE_LOG(LogTemp, Warning, TEXT("Player healed for %.2f HP (%.0f%%). Current HP: %.2f"), AmountToHeal, HealPercentage, Attr->GetHealth());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("HealPercentage is 0 or less, no healing performed."));
	}

	// Spawn efek visual
	// === DEBUG LOG UNTUK EFEK VISUAL ===
	if (!HealEffect) { UE_LOG(LogTemp, Error, TEXT("HealEffect (Niagara/Particle System) is NULL in Character Blueprint!")); }
	if (!GetMesh()) { UE_LOG(LogTemp, Error, TEXT("Character Mesh is NULL, cannot spawn effect!")); }
	// ===================================
	if (HealEffect && GetMesh())
	{
		// Simpan referensi ke komponen efek yang di-spawn
		CurrentHealEffectComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
			HealEffect,
			GetMesh(),
			HealEffectSocket,
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget,
			true
		);
		UE_LOG(LogTemp, Warning, TEXT("Heal Effect spawned!"));

		// Atur timer untuk menghancurkan efek setelah 3 detik
		GetWorldTimerManager().SetTimer(
			HealEffectTimerHandle,
			this,
			&ASlashCharacter::DestroyHealEffect, // Fungsi baru untuk menghancurkan efek
			3.0f, // Durasi dalam detik
			false // Jangan looping
		);
	}

	Attr->SetSkillOnCooldown(ESkillType::Heal);

	// Kembalikan ActionState ke Unoccupied setelah casting selesai
	ActionState = EActionState::EAS_Unoccupied;
	UE_LOG(LogTemp, Warning, TEXT("ActionState set to Unoccupied. Player should move now."));
}

void ASlashCharacter::CastFireballSkill()
{
	UAttributeComponent* Attr = GetAttributeComponent();
	if (!IsValid(Attr)) return;

	// Ambil Data Skill
	const FSkillData* FireballSkillData = Attr->GetSkillData(ESkillType::Fireball);

	// Validasi: Skill Ada & Sudah Unlock (Level > 0)
	if (!FireballSkillData || FireballSkillData->Level == 0)
	{
		// UE_LOG(LogTemp, Warning, TEXT("Fireball Skill not unlocked."));
		return;
	}

	// Validasi: Cek Cooldown Backend
	if (Attr->IsSkillOnCooldown(ESkillType::Fireball))
	{
		// UE_LOG(LogTemp, Warning, TEXT("Fireball is on cooldown."));
		return;
	}

	// Validasi: Karakter sedang nganggur?
	if (ActionState != EActionState::EAS_Unoccupied)
	{
		return;
	}

	// === [PENTING] START COOLDOWN SEKARANG ===
	// 1. Aktifkan Backend Timer (Supaya gak bisa spam tombol)
	Attr->SetSkillOnCooldown(ESkillType::Fireball);

	// 2. Aktifkan UI Timer (Supaya angka di layar jalan)
	CooldownTimerFireball = FireballSkillData->GetCooldown();
	// =========================================

	GenerateNoise(1.0f);

	// Set State ke Casting
	ActionState = EActionState::EAS_CastingSkill;

	// Mainkan Animasi
	if (FireballMontage)
	{
		UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		if (AnimInstance)
		{
			AnimInstance->Montage_Play(FireballMontage);
			AnimInstance->Montage_JumpToSection(FName("FastCastingFireBall"), FireballMontage);
		}
	}

	// Log
	// UE_LOG(LogTemp, Warning, TEXT("Fireball Cast Started. Cooldown set to: %.1f"), CooldownTimerFireball);
}

void ASlashCharacter::OnFireballCastFinished()
{
	UAttributeComponent* Attr = GetAttributeComponent();
	if (!IsValid(Attr))
	{
		UE_LOG(LogTemp, Error, TEXT("OnFireballCastFinished: Attributes Component is NULL!"));
		ActionState = EActionState::EAS_Unoccupied;
		return;
	}

	const FSkillData* FireballSkillData = Attr->GetSkillData(ESkillType::Fireball);
	if (!FireballSkillData || FireballSkillData->Level == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("OnFireballCastFinished: Fireball Skill Data is NULL or not unlocked!"));
		ActionState = EActionState::EAS_Unoccupied;
		return;
	}

	// === TAMBAHKAN LOGIKA DAMAGE BERDASARKAN LEVEL SKILL INI ===
	float CurrentDamage = FireballSkillData->DamageLevels[0]; // Default ke level 1 damage jika ada masalah
	if (FireballSkillData->DamageLevels.IsValidIndex(FireballSkillData->Level - 1))
	{
		CurrentDamage = FireballSkillData->DamageLevels[FireballSkillData->Level - 1];
	}
	// ==========================================================

	if (FireballProjectileClass)
	{
		UWorld* World = GetWorld();
		if (World)
		{
			FVector SpawnLocation = GetMesh()->GetSocketLocation(FireballSpawnSocket);
			FRotator SpawnRotation = GetControlRotation();
			SpawnLocation += GetActorForwardVector() * 100.f; // Offset sedikit ke depan

			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
			SpawnParams.Instigator = GetInstigator();

			AFireballProjectile* SpawnedFireball = World->SpawnActor<AFireballProjectile>(
				FireballProjectileClass,
				SpawnLocation,
				SpawnRotation,
				SpawnParams
			);

			if (SpawnedFireball)
			{
				// Tetapkan damage ke proyektil
				SpawnedFireball->Damage = CurrentDamage; // <--- TETAPKAN DAMAGE DI SINI

				if (IsValid(SpawnedFireball->GetSphere()))
				{
					SpawnedFireball->GetSphere()->IgnoreActorWhenMoving(this, true);
					UE_LOG(LogTemp, Warning, TEXT("Fireball Ignoring Owner Actor."));
				}
				else {
					UE_LOG(LogTemp, Error, TEXT("Fireball's SphereComponent is NULL!"));
				}

				UE_LOG(LogTemp, Warning, TEXT("Fireball Projectile Spawned with Damage: %.2f"), SpawnedFireball->Damage);
			}
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("FireballProjectileClass is NULL in Character Blueprint, cannot spawn fireball!"));
	}

	// === ATUR COOLDOWN SKILL FIREBALL BERDASARKAN LEVEL SKILL ===
	Attr->SetSkillOnCooldown(ESkillType::Fireball); // Fungsi ini sudah memeriksa cooldownlevels secara internal
	UE_LOG(LogTemp, Warning, TEXT("Fireball Skill cooldown initiated."));
	// ==========================================================

	ActionState = EActionState::EAS_Unoccupied;
	UE_LOG(LogTemp, Warning, TEXT("ActionState set to Unoccupied. Player should move now."));
}

void ASlashCharacter::CastZapSkill()
{
	UAttributeComponent* Attr = GetAttributeComponent();
	if (!IsValid(Attr)) return;

	const FSkillData* ZapSkillData = Attr->GetSkillData(ESkillType::Zap);

	// 1. Validasi: Skill harus sudah Unlock
	if (!ZapSkillData || ZapSkillData->Level == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Zap Skill not unlocked or data not found."));
		return;
	}

	// 2. CEK: Apakah sedang cooldown? (Cek Tiket)
	if (Attr->IsSkillOnCooldown(ESkillType::Zap))
	{
		UE_LOG(LogTemp, Warning, TEXT("Zap Skill is on cooldown. Cannot cast."));
		return;
	}

	// 3. CEK: Apakah karakter sedang sibuk?
	if (ActionState != EActionState::EAS_Unoccupied)
	{
		UE_LOG(LogTemp, Warning, TEXT("Character is busy, cannot cast Zap skill."));
		return;
	}

	// === PERBAIKAN UTAMA DI SINI ===

	// A. Aktifkan Cooldown Backend (Agar tidak bisa spam) [Sobek Tiket]
	Attr->SetSkillOnCooldown(ESkillType::Zap);

	// B. Aktifkan Cooldown UI (Agar angka di layar jalan mundur)
	if (ZapSkillData)
	{
		CooldownTimerZap = ZapSkillData->GetCooldown();
	}
	// ===============================

	GenerateNoise(1.0f);

	// 4. Jalankan Animasi
	ActionState = EActionState::EAS_CastingSkill;

	if (ZapMontage)
	{
		UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		if (AnimInstance)
		{
			AnimInstance->Montage_Play(ZapMontage);
			// Pastikan nama section ini benar ada di Montage Anda
			AnimInstance->Montage_JumpToSection(FName("LongCasting"), ZapMontage);
		}
	}
}

void ASlashCharacter::OnZapCastFinished()
{
	UAttributeComponent* Attr = GetAttributeComponent();
	if (!IsValid(Attr))
	{
		UE_LOG(LogTemp, Error, TEXT("OnZapCastFinished: Attributes Component is NULL!"));
		ActionState = EActionState::EAS_Unoccupied;
		return;
	}

	const FSkillData* ZapSkillData = Attr->GetSkillData(ESkillType::Zap);
	if (!ZapSkillData || ZapSkillData->Level == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("OnZapCastFinished: Zap Skill Data is NULL or not unlocked!"));
		ActionState = EActionState::EAS_Unoccupied;
		return;
	}

	// === 1. Temukan Musuh Terdekat ===
	AEnemy* NearestEnemy = nullptr;
	float NearestDistanceSq = FMath::Square(ZapMaxRange);

	for (TActorIterator<AEnemy> It(GetWorld()); It; ++It)
	{
		AEnemy* CurrentEnemy = *It;
		if (IsValid(CurrentEnemy) && !CurrentEnemy->IsDead() && CurrentEnemy != (AActor*)this)
		{
			float DistanceSq = FVector::DistSquared(GetActorLocation(), CurrentEnemy->GetActorLocation());
			if (DistanceSq < NearestDistanceSq)
			{
				NearestDistanceSq = DistanceSq;
				NearestEnemy = CurrentEnemy;
			}
		}
	}

	if (!NearestEnemy)
	{
		UE_LOG(LogTemp, Warning, TEXT("OnZapCastFinished: No valid enemy found within range for Zap skill."));
		ActionState = EActionState::EAS_Unoccupied;
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("OnZapCastFinished: Zap target found: %s"), *NearestEnemy->GetName());

	// === 2. Tentukan Damage Berdasarkan Level Skill ===
	float CurrentDamage = ZapSkillData->DamageLevels[0];
	if (ZapSkillData->DamageLevels.IsValidIndex(ZapSkillData->Level - 1))
	{
		CurrentDamage = ZapSkillData->DamageLevels[ZapSkillData->Level - 1];
	}

	// === 3. Terapkan Damage ke Target Utama & Spawn Efek Target ===
	AActor* HitterActor = this; // Pemain adalah hitter
	AController* HitterController = GetInstigatorController(); // Controller pemain

	// === PERUBAHAN KRUSIAL DI SINI: GUNAKAN EVENT DISPATCHER ===
	if (OnSkillDamageApplied.IsBound()) // Periksa apakah Event Dispatcher terbind di Blueprint
	{
		OnSkillDamageApplied.Broadcast(NearestEnemy, CurrentDamage); // Broadcast ke Blueprint
		UE_LOG(LogTemp, Warning, TEXT("Zap Broadcasted Damage Event to Blueprint for primary target: %s. Amount: %.2f"), *NearestEnemy->GetName(), CurrentDamage);
	}
	else // Fallback jika Event Dispatcher tidak terbind di Blueprint (kasus C++ murni)
	{
		FDamageEvent DamageEvent; // Diperlukan untuk TakeDamage fallback
		NearestEnemy->TakeDamage(CurrentDamage, DamageEvent, HitterController, HitterActor);
		UE_LOG(LogTemp, Warning, TEXT("Zap used Actor::TakeDamage() on primary target: %s. Amount: %.2f (Fallback)"), *NearestEnemy->GetName(), CurrentDamage);
	}
	// ==========================================================

	// PANGGIL HITINTERFACE UNTUK TARGET UTAMA (Ini tetap)
	IHitInterface* PrimaryHitInterface = Cast<IHitInterface>(NearestEnemy);
	if (PrimaryHitInterface)
	{
		PrimaryHitInterface->Execute_GetHit(NearestEnemy, NearestEnemy->GetActorLocation(), HitterActor);
		UE_LOG(LogTemp, Warning, TEXT("Zap called HitInterface on primary target: %s"), *NearestEnemy->GetName());
	}

	// PUTAR SUARA HIT ZAP UNTUK TARGET UTAMA (Ini tetap)
	if (ZapHitSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ZapHitSound, NearestEnemy->GetActorLocation());
	}

	// Spawn efek petir pada target utama (Ini tetap)
	if (ZapTargetEffect && NearestEnemy->GetMesh())
	{
		CurrentZapTargetEffectComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
			ZapTargetEffect,
			NearestEnemy->GetMesh(),
			NAME_None,
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget,
			true
		);
		if (CurrentZapTargetEffectComponent)
		{
			GetWorldTimerManager().SetTimer(
				ZapTargetEffectTimerHandle,
				this,
				&ASlashCharacter::DestroyZapTargetEffect,
				5.0f,
				false
			);
			UE_LOG(LogTemp, Warning, TEXT("Zap Target Effect spawned on %s with 5s lifespan (via timer)."), *NearestEnemy->GetName());
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to spawn Zap Target Effect component!"));
		}
	}


	// === 4. Terapkan Damage Area (AoE) ke Musuh di Sekitar ===
	TArray<FOverlapResult> OverlapResults;
	FCollisionShape SphereCollision = FCollisionShape::MakeSphere(ZapAoERadius);

	bool bHasOverlap = GetWorld()->OverlapMultiByChannel(
		OverlapResults,
		NearestEnemy->GetActorLocation(),
		FQuat::Identity,
		ECollisionChannel::ECC_Pawn,
		SphereCollision
	);

	if (bHasOverlap)
	{
		for (const FOverlapResult& OverlapResult : OverlapResults)
		{
			AActor* OverlappedActor = OverlapResult.GetActor();
			AEnemy* AoEEnemy = Cast<AEnemy>(OverlappedActor);
			if (IsValid(AoEEnemy) && AoEEnemy != NearestEnemy && !AoEEnemy->IsDead() && AoEEnemy != (AActor*)this)
			{
				// === PERUBAHAN KRUSIAL DI SINI: GUNAKAN EVENT DISPATCHER ===
				if (OnSkillDamageApplied.IsBound())
				{
					OnSkillDamageApplied.Broadcast(AoEEnemy, CurrentDamage);
					UE_LOG(LogTemp, Warning, TEXT("Zap Broadcasted Damage Event to Blueprint for AoE target: %s. Amount: %.2f"), *AoEEnemy->GetName(), CurrentDamage);
				}
				else // Fallback
				{
					FDamageEvent DamageEvent; // Diperlukan untuk TakeDamage fallback
					AoEEnemy->TakeDamage(CurrentDamage, DamageEvent, HitterController, HitterActor);
					UE_LOG(LogTemp, Warning, TEXT("Zap used Actor::TakeDamage() on AoE target: %s. Amount: %.2f (Fallback)"), *AoEEnemy->GetName(), CurrentDamage);
				}
				// ==========================================================

				// PANGGIL HITINTERFACE UNTUK TARGET AOE (Ini tetap)
				IHitInterface* AoEHitInterface = Cast<IHitInterface>(AoEEnemy);
				if (AoEHitInterface)
				{
					AoEHitInterface->Execute_GetHit(AoEEnemy, AoEEnemy->GetActorLocation(), HitterActor);
					UE_LOG(LogTemp, Warning, TEXT("Zap called HitInterface on AoE target: %s"), *AoEEnemy->GetName());
				}

				// PUTAR SUARA HIT ZAP UNTUK TARGET AOE (Ini tetap)
				if (ZapHitSound)
				{
					UGameplayStatics::PlaySoundAtLocation(this, ZapHitSound, AoEEnemy->GetActorLocation());
				}
			}
		}
	}

	// Spawn efek ledakan AoE di lokasi target utama (Ini tetap)
	if (ZapAoEEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this,
			ZapAoEEffect,
			NearestEnemy->GetActorLocation(),
			FRotator::ZeroRotator,
			FVector(1.0f, 1.0f, 1.0f),
			true
		);
		UE_LOG(LogTemp, Warning, TEXT("Zap AoE Effect spawned at %s."), *NearestEnemy->GetActorLocation().ToString());
	}

	// === 5. Atur Cooldown Skill Zap ===
	Attr->SetSkillOnCooldown(ESkillType::Zap);
	UE_LOG(LogTemp, Warning, TEXT("Zap Skill cooldown initiated."));

	// Kembalikan ActionState ke Unoccupied setelah casting selesai
	ActionState = EActionState::EAS_Unoccupied;
	UE_LOG(LogTemp, Warning, TEXT("ActionState set to Unoccupied. Player should move now."));
}

bool ASlashCharacter::IsUnoccupied()
{
	return ActionState == EActionState::EAS_Unoccupied;
}

void ASlashCharacter::InitializeSlashOverlay()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController)
	{
		ASlashHUD* SlashHUD = Cast<ASlashHUD>(PlayerController->GetHUD());
		if (SlashHUD)
		{
			SlashOverlay = SlashHUD->GetSlashOverlay();
			if (SlashOverlay && Attributes)
			{
				SlashOverlay->SetHealtBarPercent(Attributes->GetHealthPercent());
				SlashOverlay->SetStaminaBarPercent(1.f);
				SlashOverlay->SetGold(0);
				SlashOverlay->SetSoul(0);
				SlashOverlay->SetSkillPoint(Attributes->GetSkillPoints());
			}
		}
	}
	ActionState = EActionState::EAS_Unoccupied;
}

void ASlashCharacter::SetHUDHealt()
{
	if (SlashOverlay && Attributes)
	{
		SlashOverlay->SetHealtBarPercent(Attributes->GetHealthPercent());
	}
}

void ASlashCharacter::ToggleStatusPanel()
{
	if (!SlashOverlay || !SlashOverlay->PopUpStatusAndLevelUP) return;

	// Jangan ganggu jika Tutorial sedang buka
	if (TutorialWidget && TutorialWidget->IsInViewport()) return;

	bool bIsAlreadyOpen = SlashOverlay->PopUpStatusAndLevelUP->GetVisibility() == ESlateVisibility::Visible;

	// Matikan Skill Panel dulu (Switching mulus)
	if (SlashOverlay->PopUpSKill)
	{
		SlashOverlay->PopUpSKill->SetVisibility(ESlateVisibility::Hidden);
		SlashOverlay->PopUpSKill->SetIsEnabled(false);
	}

	if (bIsAlreadyOpen)
	{
		// MENUTUP
		SlashOverlay->PopUpStatusAndLevelUP->SetVisibility(ESlateVisibility::Hidden);
		SlashOverlay->PopUpStatusAndLevelUP->SetIsEnabled(false);
		CurrentPopupType = EPopupType::NONE;

		if (CloseStatusSound) UGameplayStatics::PlaySound2D(this, CloseStatusSound);

		// Resume Game (Unfreeze)
		SetUIMode(false, false, nullptr);
	}
	else
	{
		// MEMBUKA
		SlashOverlay->PopUpStatusAndLevelUP->SetVisibility(ESlateVisibility::Visible);
		SlashOverlay->PopUpStatusAndLevelUP->SetIsEnabled(true);
		CurrentPopupType = EPopupType::STATUS;

		SetHUDAndStatus();
		if (OpenStatusSound) UGameplayStatics::PlaySound2D(this, OpenStatusSound);

		// Buka Menu + JANGAN PAUSE (False) -> Cuma Freeze Karakter
		SetUIMode(true, false, SlashOverlay->PopUpStatusAndLevelUP);
	}
}

void ASlashCharacter::ToggleSkillPopup()
{
	if (!SlashOverlay || !SlashOverlay->PopUpSKill) return;
	if (TutorialWidget && TutorialWidget->IsInViewport()) return;

	bool bIsAlreadyOpen = SlashOverlay->PopUpSKill->GetVisibility() == ESlateVisibility::Visible;

	// Matikan Status Panel dulu
	if (SlashOverlay->PopUpStatusAndLevelUP)
	{
		SlashOverlay->PopUpStatusAndLevelUP->SetVisibility(ESlateVisibility::Hidden);
		SlashOverlay->PopUpStatusAndLevelUP->SetIsEnabled(false);
	}

	if (bIsAlreadyOpen)
	{
		// MENUTUP
		SlashOverlay->PopUpSKill->SetVisibility(ESlateVisibility::Hidden);
		SlashOverlay->PopUpSKill->SetIsEnabled(false);
		CurrentPopupType = EPopupType::NONE;

		if (CloseSkillPanelSound) UGameplayStatics::PlaySound2D(this, CloseSkillPanelSound);

		// Resume Game
		SetUIMode(false, false, nullptr);
	}
	else
	{
		// MEMBUKA
		SlashOverlay->PopUpSKill->SetVisibility(ESlateVisibility::Visible);
		SlashOverlay->PopUpSKill->SetIsEnabled(true);
		CurrentPopupType = EPopupType::SKILL;

		SetSkillWidgetUI();
		if (OpenSkillPanelSound) UGameplayStatics::PlaySound2D(this, OpenSkillPanelSound);

		// Buka Menu + JANGAN PAUSE (False)
		SetUIMode(true, false, SlashOverlay->PopUpSKill);
	}
}

void ASlashCharacter::CloseAllPopups()
{
	if (!SlashOverlay) return;

	// Sembunyikan semua panel
	if (SlashOverlay->PopUpStatusAndLevelUP)
	{
		SlashOverlay->PopUpStatusAndLevelUP->SetVisibility(ESlateVisibility::Hidden);
		SlashOverlay->PopUpStatusAndLevelUP->SetIsEnabled(false);
	}

	if (SlashOverlay->PopUpSKill)
	{
		SlashOverlay->PopUpSKill->SetVisibility(ESlateVisibility::Hidden);
		SlashOverlay->PopUpSKill->SetIsEnabled(false);
	}

	CurrentPopupType = EPopupType::NONE;
}

void ASlashCharacter::SwitchLockTarget(float ScrollValue)
{
	if (!bIsLockedOn || !LockedTarget || ScrollValue == 0.f || !bCanSwitchLockTarget) return;

	bCanSwitchLockTarget = false;
	GetWorld()->GetTimerManager().SetTimer(
		LockSwitchCooldownTimer, this,
		&ASlashCharacter::ResetLockSwitchCooldown,
		LockSwitchCooldownTime, false
	);

	TArray<AEnemy*> PotentialTargets;

	for (TActorIterator<AEnemy> It(GetWorld()); It; ++It)
	{
		AEnemy* Enemy = *It;
		if (!Enemy || Enemy == LockedTarget || Enemy->IsDead()) continue;

		const float Distance = FVector::Dist(GetActorLocation(), Enemy->GetActorLocation());
		if (Distance <= 1500.f)
		{
			PotentialTargets.Add(Enemy);
		}
	}

	if (PotentialTargets.Num() == 0) return;

	AEnemy* BestTarget = nullptr;
	float BestDot = -1.f;

	const FVector ToCurrent = (LockedTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	const FVector RightVector = GetActorRightVector();

	for (AEnemy* Enemy : PotentialTargets)
	{
		const FVector ToOther = (Enemy->GetActorLocation() - GetActorLocation()).GetSafeNormal();
		float Dot = FVector::DotProduct(RightVector, ToOther);

		if ((ScrollValue > 0 && Dot < 0 && FMath::Abs(Dot) > BestDot) ||
			(ScrollValue < 0 && Dot > 0 && FMath::Abs(Dot) > BestDot))
		{
			BestDot = FMath::Abs(Dot);
			BestTarget = Enemy;
		}
	}

	if (BestTarget)
	{
		LockedTarget = BestTarget;
	}
}

void ASlashCharacter::ResetLockSwitchCooldown()
{
	bCanSwitchLockTarget = true;
}

void ASlashCharacter::DestroyZapTargetEffect()
{
	if (IsValid(CurrentZapTargetEffectComponent))
	{
		CurrentZapTargetEffectComponent->DestroyComponent();
		CurrentZapTargetEffectComponent = nullptr;
		UE_LOG(LogTemp, Warning, TEXT("Zap Target Effect destroyed by timer."));
	}
}

void ASlashCharacter::ToggleLockOn()
{
	if (bIsLockedOn)
	{
		bIsLockedOn = false;
		LockedTarget = nullptr;
	}
	else
	{
		LockedTarget = FindNearestEnemy();
		bIsLockedOn = LockedTarget != nullptr;
	}
}

void ASlashCharacter::HandleLockOnCamera(float DeltaTime)
{
	if (!LockedTarget) return;

	FVector TargetLocation = LockedTarget->GetActorLocation();
	TargetLocation.Z += -150.f;
	FVector CharacterLocation = GetActorLocation();

	FRotator LookAtRotation = (TargetLocation - CharacterLocation).Rotation();
	FRotator CurrentRotation = GetControlRotation();

	FRotator NewControlRotation = FMath::RInterpTo(CurrentRotation, LookAtRotation, DeltaTime, LockInterpSpeed);

	Controller->SetControlRotation(NewControlRotation);
}

void ASlashCharacter::GameOverFinished()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		ASlashHUD* SlashHUD = Cast<ASlashHUD>(PlayerController->GetHUD());
		if (SlashHUD)
		{
			SlashHUD->ShowGameOverWidget();
		}
	}
}

void ASlashCharacter::GenerateNoise(float Loudness)
{
	MakeNoise(Loudness, this, GetActorLocation(), 0.0f, FName("Suara"));
}

void ASlashCharacter::SetUIMode(bool bIsMenuOpen, bool bShouldPauseGame, UWidget* WidgetToFocus)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	if (bIsMenuOpen)
	{
		// --- MENU DIBUKA ---
		PC->bShowMouseCursor = true;

		FInputModeGameAndUI InputMode;
		if (WidgetToFocus)
		{
			InputMode.SetWidgetToFocus(WidgetToFocus->TakeWidget());
		}
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);

		if (bShouldPauseGame)
		{
			UGameplayStatics::SetGamePaused(GetWorld(), true);
		}
		else
		{
			// --- [PERBAIKAN UTAMA DI SINI] ---
			// Cek dulu: Kalau input SUDAH di-ignore, JANGAN ignore lagi.
			// Ini mencegah "Stacking" (penumpukan) perintah kunci gerak.

			if (!PC->IsMoveInputIgnored())
			{
				PC->SetIgnoreMoveInput(true);
			}

			if (!PC->IsLookInputIgnored())
			{
				PC->SetIgnoreLookInput(true);
			}
		}
	}
	else
	{
		// --- MENU DITUTUP ---
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());

		UGameplayStatics::SetGamePaused(GetWorld(), false);

		// Kita panggil Reset (False) sekali saja sudah cukup untuk membuka kuncinya
		// karena kita sudah mencegah penumpukan di atas.
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
	}
}

// ============================================================
// Efek berkedip saat Dodge (I-Frame Visual)
// Dipanggil berulang oleh DodgeBlinkTimer setiap 0.1 detik
// ============================================================
void ASlashCharacter::BlinkMesh()
{
	if (!GetMesh()) return;

	// Toggle: kalau sedang terlihat → sembunyikan, dan sebaliknya
	const bool bCurrentlyVisible = GetMesh()->IsVisible();
	GetMesh()->SetVisibility(!bCurrentlyVisible);

	// Rambut & alis adalah komponen terpisah (UGroomComponent),
	// harus di-toggle secara manual agar ikut berkedip
	if (Hair) Hair->SetVisibility(!bCurrentlyVisible);
	if (Eyebrows) Eyebrows->SetVisibility(!bCurrentlyVisible);
}

bool USlashOverlay::IsStatusPanelVisible() const
{
	return PopUpStatusAndLevelUP && PopUpStatusAndLevelUP->GetVisibility() == ESlateVisibility::Visible;
}