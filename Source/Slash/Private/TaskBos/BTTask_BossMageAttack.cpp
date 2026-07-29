// Fill out your copyright notice in the Description page of Project Settings.


#include "TaskBos/BTTask_BossMageAttack.h"
#include "AIController.h" // Diperlukan untuk GetPawn
#include "Bos/BossCharacter.h" // Untuk akses ke karakter bos
#include "FireBall/FireballProjectile.h" // Proyektil
#include "BehaviorTree/BlackboardComponent.h" // Untuk akses Blackboard
#include "Animation/AnimMontage.h" // Untuk AnimMontage
#include "Animation/AnimInstance.h" // Untuk AnimInstance
#include "Kismet/GameplayStatics.h" // Untuk SpawnActor
#include "Kismet/KismetMathLibrary.h"
#include "Components/SphereComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

UBTTask_BossMageAttack::UBTTask_BossMageAttack()
{
    NodeName = "Mage Attack"; // Nama yang akan muncul di Behavior Tree
}

EBTNodeResult::Type UBTTask_BossMageAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (!IsValid(AIController)) return EBTNodeResult::Failed;

    ABossCharacter* BossCharacter = Cast<ABossCharacter>(AIController->GetPawn());
    if (!IsValid(BossCharacter)) return EBTNodeResult::Failed;

    // Set IsCasting di Blackboard
    OwnerComp.GetBlackboardComponent()->SetValueAsBool(FName("IsCasting"), true);

    // Hentikan gerakan bos saat casting
    if (BossCharacter->GetCharacterMovement())
    {
        BossCharacter->GetCharacterMovement()->StopMovementImmediately();
    }

    // Mainkan Anim Montage
    if (AttackMontage && BossCharacter->GetMesh())
    {
        UAnimInstance* AnimInstance = BossCharacter->GetMesh()->GetAnimInstance();
        if (AnimInstance)
        {
            // Ikat callback ketika montage selesai diputar
            AnimInstance->OnMontageEnded.AddDynamic(this, &UBTTask_BossMageAttack::OnMontageEnded);
            AnimInstance->Montage_Play(AttackMontage);

            // Spawn proyektil di sini, atau dari Anim Notify di OnMontageEnded
            // Untuk kesederhanaan, kita akan spawn di sini.
            // Jika ingin disinkronkan dengan animasi, gunakan Anim Notify.
            if (BossProjectileClass)
            {
                UWorld* World = BossCharacter->GetWorld();
                if (World)
                {
                    FVector SpawnLocation = BossCharacter->GetMesh()->GetSocketLocation(ProjectileSpawnSocket);
                    // Arah tembakan proyektil ke target pemain
                    FVector TargetLocation = OwnerComp.GetBlackboardComponent()->GetValueAsVector(FName("TargetActor")); // Perlu Blackboard key TargetActor

                    // Jika TargetActor adalah Object, bukan Vector
                    AActor* TargetActor = Cast<AActor>(OwnerComp.GetBlackboardComponent()->GetValueAsObject(FName("TargetActor")));
                    if (IsValid(TargetActor))
                    {
                        TargetLocation = TargetActor->GetActorLocation();
                    }
                    else {
                        UE_LOG(LogTemp, Warning, TEXT("BTTask_BossMageAttack: TargetActor is NULL in Blackboard. Firing straight."));
                        TargetLocation = BossCharacter->GetActorLocation() + BossCharacter->GetActorForwardVector() * 1000.f; // Default ke depan
                    }

                    FRotator SpawnRotation = UKismetMathLibrary::FindLookAtRotation(SpawnLocation, TargetLocation);

                    FActorSpawnParameters SpawnParams;
                    SpawnParams.Owner = BossCharacter;
                    SpawnParams.Instigator = BossCharacter->GetInstigator();

                    AFireballProjectile* SpawnedProjectile = World->SpawnActor<AFireballProjectile>(
                        BossProjectileClass,
                        SpawnLocation,
                        SpawnRotation,
                        SpawnParams
                    );
                    if (SpawnedProjectile)
                    {
                        SpawnedProjectile->Damage = AttackDamage; // Set damage proyektil
                        if (IsValid(SpawnedProjectile->GetSphere()))
                        {
                            SpawnedProjectile->GetSphere()->IgnoreActorWhenMoving(BossCharacter, true);
                        }
                        UE_LOG(LogTemp, Warning, TEXT("Boss Mage Fired Projectile!"));
                    }
                }
            }

            // Kita akan menunggu Anim Montage selesai untuk menyelesaikan Task
            return EBTNodeResult::InProgress;
        }
    }
    return EBTNodeResult::Failed; // Jika Anim Montage tidak bisa diputar
}

void UBTTask_BossMageAttack::OnMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
    // Menyelesaikan Task Behavior Tree setelah Anim Montage selesai
    UBehaviorTreeComponent* OwnerComp = Cast<UBehaviorTreeComponent>(GetOuter());
    if (OwnerComp)
    {
        OwnerComp->GetBlackboardComponent()->SetValueAsBool(FName("IsCasting"), false);
        FinishLatentTask(*OwnerComp, EBTNodeResult::Succeeded);
    }
}