// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/HealthBarComponent.h"
#include "HUD/HealthBar.h"
#include "Components/ProgressBar.h"

void UHealthBarComponent::SetHealthPercent(float Percent)
{
	UE_LOG(LogTemp, Warning, TEXT("UHealthBarComponent::SetHealthPercent called with Percent: %f"), Percent);
	// ===============================

	if (HealthBarWidget == nullptr)
	{
		HealthBarWidget = Cast<UHealthBar>(GetUserWidgetObject());
		// === TAMBAHKAN LOG DEBUG INI ===
		if (HealthBarWidget == nullptr)
		{
			UE_LOG(LogTemp, Error, TEXT("UHealthBarComponent: Failed to cast UserWidgetObject to UHealthBar!"));
		}
		else {
			UE_LOG(LogTemp, Warning, TEXT("UHealthBarComponent: HealthBarWidget successfully casted."));
		}
		// ===============================
	}

	if (HealthBarWidget && HealthBarWidget->HealthBar)
	{
		HealthBarWidget->HealthBar->SetPercent(Percent);
		// === TAMBAHKAN LOG DEBUG INI ===
		UE_LOG(LogTemp, Warning, TEXT("HealthBarWidget->HealthBar->SetPercent called with Percent: %f"), Percent);
		// ===============================
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("UHealthBarComponent: HealthBarWidget or HealthBar is NULL, cannot set percent!"));
	}
}

void UHealthBarComponent::SetEnemyDisplayName(const FString& Name)
{
	if (HealthBarWidget == nullptr)
	{
		HealthBarWidget = Cast<UHealthBar>(GetUserWidgetObject());
	}

	if (HealthBarWidget)
	{
		HealthBarWidget->SetEnemyName(Name);
	}
}
