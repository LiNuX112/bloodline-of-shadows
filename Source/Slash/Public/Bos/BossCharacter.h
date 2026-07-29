// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enemy/Enemy.h"
#include "BossCharacter.generated.h"


class ABossAIController;
/**
 * 
 */
UCLASS()
class SLASH_API ABossCharacter : public AEnemy
{
	GENERATED_BODY()
	
public:
	// Sets default values for this actor's properties
	ABossCharacter();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// === TAMBAHKAN INI ===
	// Properti untuk menetapkan AIControllerClass yang akan digunakan oleh bos ini
	// Akan disetel di konstruktor C++ atau di Blueprint
	UPROPERTY(EditAnywhere, Category = "AI")
	TSubclassOf<AAIController> BossAIControllerClass;
	// =====================

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;
};
