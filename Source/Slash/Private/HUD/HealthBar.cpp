// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/HealthBar.h"
#include "Components/TextBlock.h"

void UHealthBar::SetEnemyName(const FString& Name)
{
	if (EnemyName)
	{
		EnemyName->SetText(FText::FromString(Name));
	}
}
