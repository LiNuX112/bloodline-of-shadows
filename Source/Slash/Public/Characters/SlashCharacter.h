// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseCharacter.h"
#include "Delegates/Delegate.h"
#include "Delegates/DelegateCombinations.h"
#include "CharacterTypes.h"
#include "Enemy/Enemy.h"
#include "Voice/VoiceCommandComponent.h"
#include "Interfaces/PickupInterface.h"
#include "Dialog/DialogueComponent.h"
#include "Components/CapsuleComponent.h"
#include "Quest/QuestComponent.h"
#include "SlashCharacter.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStopTrapActivated, float, TrapDuration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSkillDamageApplied, AActor*, TargetActor, float, DamageAmount);

UENUM(BlueprintType)
enum class EPopupType : uint8
{
	NONE UMETA(DisplayName = "None"),
	STATUS UMETA(DisplayName = "Status"),
	SKILL UMETA(DisplayName = "Skill")
};

class USpringArmComponent;
class UWidget;
class UCameraComponent;
class UGroomComponent;
class AItem;
class ASoul;
class ATreasure;
class UAnimMontage;
class USlashOverlay;
class UVoiceCommandComponent;
class UNiagaraSystem;
class UNiagaraComponent;
class AFireballProjectile;
//class BPI_ActivatableTrap;


UCLASS()
class SLASH_API ASlashCharacter : public ABaseCharacter, public IPickupInterface
{
	GENERATED_BODY()

public:
	ASlashCharacter();

	UAttributeComponent* GetAttributeComponent() const;
	UQuestComponent* GetQuestComponent() const { return QuestComponent; }
	AActor* LockedTarget = nullptr;
	bool bIsLockedOn = false;
	float LockInterpSpeed = 7.f;
	bool IsTriggerAlreadyActivated(FName TriggerID);
	FVector BossDeathLocation;

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void Jump() override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter) override;
	
	UFUNCTION(BlueprintCallable)
	virtual void SetOverlappingItem(AItem* Item) override;
	virtual void AddSouls(ASoul* Soul) override;
	virtual void AddGold(ATreasure* Treasure) override;
	void BindAttributeComponentToOverlay();
	void SetSkillWidgetUI();
	void ToggleStatusPanel();
	void DestroyHealEffect();
	void SetOverlappingInteractableActor(AActor* Actor) { OverlappingInteractableActor = Actor; }
	void AddActivatedTrigger(FName TriggerID);
	void SetStoryItemCollected();

	UFUNCTION(BlueprintPure)
	FORCEINLINE AItem* GetOverlappingItem() const { return OverlappingItem; }

	UFUNCTION(BlueprintCallable, Category = "SaveSystem")
	void SaveGame();

	UFUNCTION(BlueprintCallable, Category = "SaveSystem")
	void LoadGame();

	UFUNCTION()
	void OnCharacterCapsuleOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnCharacterCapsuleOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
	
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ToggleTutorialMenu();

	UFUNCTION(BlueprintCallable)
	void AddDefeatedBoss(FName BossTag);

	UFUNCTION(BlueprintCallable)
	bool IsBossDefeated(FName BossTag) const;

	UFUNCTION(BlueprintCallable, Category = "Weapon Upgrade")
	bool TryUpgradeWeapon(); // Return true jika berhasil

	UFUNCTION(BlueprintCallable, Category = "Weapon Upgrade")
	int32 GetUpgradeCostWeapon() const;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	AWeapon* GetEquippedWeapon() const { return EquippedWeapon; }

	// Fungsi khusus yang hanya dipanggil tombol APPLY
	UFUNCTION(BlueprintCallable, Category = "SaveData")
	void SaveVoiceSettingsOnly();

	// Fungsi untuk memuat settings saat game baru mulai
	UFUNCTION(BlueprintCallable, Category = "SaveData")
	void LoadVoiceSettingsOnly();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	USoundBase* LevelUpSound;

	UPROPERTY(EditAnywhere, Category = "Audio|Status")
	USoundBase* OpenStatusSound;

	UPROPERTY(EditAnywhere, Category = "Audio|Status")
	USoundBase* CloseStatusSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Skill")
	USoundBase* SkillUnlockSound; // Suara saat meng-unlock skill

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Skill")
	USoundBase* SkillUpgradeSound; // Suara saat meng-upgrade skill

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Skill")
	USoundBase* OpenSkillPanelSound; // Suara saat membuka pop up skill

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Skill")
	USoundBase* CloseSkillPanelSound; // Suara saat menutup pop up skill

	// --- STATUS UNLOCK SKILL (Apakah pemain sudah punya skill ini?) ---
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Skills")
	bool bHasSkillFireball = false; // Default false (kosong di awal)

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Skills")
	bool bHasSkillZap = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Skills")
	bool bHasSkillHeal = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Skills")
	bool bHasSkillTimeStop = false;

	// --- WAKTU COOLDOWN (Waktu tersisa dalam detik) ---
	// Variabel ini akan kita kurangi di Tick
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Skills")
	float CooldownTimerFireball = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Skills")
	float CooldownTimerZap = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Skills")
	float CooldownTimerHeal = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Skills")
	float CooldownTimerTimeStop = 0.0f;

	// --- MAX COOLDOWN (Untuk referensi bar jika nanti mau bikin progress bar) ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Skills")
	float MaxCooldownFireball = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Heal")
	UAnimMontage* HealMontage; // Animasi saat melakukan heal

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Heal")
	UNiagaraSystem* HealEffect; // Efek visual heal (bisa juga UParticleSystem*)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Heal")
	FName HealEffectSocket = FName("HealSocket");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Fireball")
	UAnimMontage* FireballMontage; // Animasi saat melakukan casting Fireball

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Fireball")
	TSubclassOf<AFireballProjectile> FireballProjectileClass; // Blueprint Class dari proyektil Fireball

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Fireball")
	FName FireballSpawnSocket = FName("FireBallSocket");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Zap")
	UAnimMontage* ZapMontage; // Animasi saat melakukan casting Zap

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Zap")
	UNiagaraSystem* ZapTargetEffect; // Efek visual saat menyambar target utama (petir)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Zap")
	UNiagaraSystem* ZapAoEEffect; // Efek visual untuk damage area (ledakan)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Zap")
	UNiagaraSystem* ZapChainEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Zap")
	float ZapAoERadius = 300.f; // Radius area efek Zap

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Zap")
	float ZapMaxRange = 1500.f; // Jarak maksimum untuk menemukan target terdekat

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Skill|Zap")
	USoundBase* ZapHitSound; // Suara saat Zap mengenai target

	UFUNCTION(BlueprintCallable, Category = "Skill")
	void CastHealSkill();

	UFUNCTION(BlueprintCallable)
	void OnHealCastFinished();

	UFUNCTION(BlueprintCallable, Category = "Skill")
	void CastFireballSkill();

	// Fungsi untuk dipanggil dari Anim Notify Fireball setelah casting animasi selesai
	UFUNCTION(BlueprintCallable)
	void OnFireballCastFinished();

	UFUNCTION(BlueprintCallable, Category = "Skill")
	void CastZapSkill();

	// Fungsi untuk dipanggil dari Anim Notify Zap setelah casting animasi selesai
	UFUNCTION(BlueprintCallable)
	void OnZapCastFinished();


	UFUNCTION(BlueprintCallable, Category = "Skill")
	void CastStopTrapSkill();

	UFUNCTION(BlueprintCallable)
	void OnStopTrapCastFinished();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void OpenSkillUpgradeOverlay();

	UPROPERTY(BlueprintAssignable, Category = "Skill")
	FOnStopTrapActivated OnStopTrapActivated;

	UPROPERTY(BlueprintAssignable, Category = "Skill")
	FOnSkillDamageApplied OnSkillDamageApplied;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	USoundBase* ToggleStatusSound;
protected:
	virtual void BeginPlay() override;

	void SetHUDAndStatus();
	void ToggleQuestLog();

	/** Callbacks for input */
	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void EkeyPressed();
	virtual void Attack() override;
	void Dodge();
	void Interact();

	/** Combat */
	void EquipWeapon(AWeapon* Weapon);
	virtual void AttackEnd() override;
	virtual void DodgeEnd() override;
	virtual bool CanAttack() override;
	bool CanDisarm();
	bool CanArm();
	void Disarm();
	void Arm();
	void PlayEquipMontage(const FName& SectionName);
	virtual void Die_Implementation() override;
	bool HasEnoughStamina();
	bool IsOccupied();
	AActor* FindNearestEnemy();
	void ToggleLockOn();
	void HandleLockOnCamera(float DeltaTime);
	void GameOverFinished();
	void GenerateNoise(float Loudness = 1.0f);
	void SetUIMode(bool bIsMenuOpen, bool bShouldPauseGame, UWidget* WidgetToFocus);
	//void FaceLockedTarget(float DeltaTime);

	UFUNCTION(BlueprintCallable)
	void AttachWeaponToBack();

	UFUNCTION(BlueprintCallable)
	void AttachWeaponToHand();

	UFUNCTION(BlueprintCallable)
	void FinishEquipping();

	UFUNCTION(BlueprintCallable)
	void HitReactEnd();

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	USlashOverlay* SlashOverlay;

	// Fungsi untuk dipanggil dari Anim Notify setelah casting animasi selesai
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UQuestComponent* QuestComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Montage")
	UAnimMontage* AFKMontage;

	// Class Widget Tutorial yang akan kita set di Blueprint
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> TutorialWidgetClass;

	// Instance Widget yang disimpan di memori
	UPROPERTY()
	UUserWidget* TutorialWidget;

	// Suara saat buka/tutup (Opsional, biar keren)
	UPROPERTY(EditAnywhere, Category = "Audio|UI")
	USoundBase* OpenTutorialSound;

	UPROPERTY(VisibleAnywhere, Category = "SaveSystem")
	TArray<FName> DefeatedBossesList;

	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	TArray<FName> ActivatedTriggersList;

	UPROPERTY(EditAnywhere, Category = "SaveSystem")
	TSubclassOf<class AItem> StoryItemClass;

private:
	UPROPERTY()
	EPopupType CurrentPopupType = EPopupType::NONE;

	FTimerHandle LockSwitchCooldownTimer;
	bool bCanSwitchLockTarget = true;
	float LockSwitchCooldownTime = 0.3f;
	FTimerHandle HealEffectTimerHandle;
	FTimerHandle ZapTargetEffectTimerHandle;
	float AFKTimer = 0.f;

	// Timer untuk efek berkedip saat dodge (i-frame)
	FTimerHandle DodgeBlinkTimer;
	bool bIsAFK = false;

	UPROPERTY(EditAnywhere, Category = "AFK System")
	float AFKThreshold = 10.f;

	bool IsUnoccupied();
	void InitializeSlashOverlay();
	void SetHUDHealt();
	void ToggleSkillPopup();
	void CloseAllPopups();
	void SwitchLockTarget(float ScrollValue);
	void ResetLockSwitchCooldown();
	void DestroyZapTargetEffect();
	void AddCollectedItemToSave(AItem* Item);
	void ResetAFKTimer();
	void BlinkMesh(); // Dipanggil berulang saat dodge untuk efek berkedip

	/** Character Componets */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	TArray<FName> HeldItemTags;

	UPROPERTY(VisibleAnywhere)
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere)
	UCameraComponent* ViewCamera;

	UPROPERTY(VisibleAnywhere, Category = Hair)
	UGroomComponent* Hair;

	UPROPERTY(VisibleAnywhere, Category = Hair)
	UGroomComponent* Eyebrows;

	UPROPERTY(VisibleInstanceOnly)
	AItem* OverlappingItem;
	
	UPROPERTY(EditDefaultsOnly, Category = Montage)
	UAnimMontage* EquipMontage;

	ECharacterState CharacterState = ECharacterState::ECS_Unequipped;

	/*UPROPERTY(BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	EActionState ActionState = EActionState::EAS_Unoccupied;*/

	UPROPERTY()
	UNiagaraComponent* CurrentHealEffectComponent;

	UPROPERTY()
	UNiagaraComponent* CurrentZapTargetEffectComponent; // Untuk menyimpan referensi efek Zap

	UPROPERTY()
	AActor* OverlappingInteractableActor;

	UPROPERTY(EditDefaultsOnly, Category = Montage)
	UAnimMontage* StopTrapMontage;

public:
	FORCEINLINE ECharacterState GetCharacterState() const { return CharacterState; }
	FORCEINLINE EActionState GetActionState() const { return ActionState; }
};