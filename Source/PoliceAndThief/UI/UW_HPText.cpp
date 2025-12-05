// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/UW_HPText.h"

#include "Component/PATStatusComponent.h"
#include "Components/TextBlock.h"
#include "Character/PATPlayerCharacter.h"

UUW_HPText::UUW_HPText(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UUW_HPText::NativeConstruct()
{
	Super::NativeConstruct();

	APATPlayerCharacter* OwningCharacter = Cast<APATPlayerCharacter>(OwningActor);
	if (IsValid(OwningCharacter) == true)
	{
	}
}

void UUW_HPText::InitializeHPTextWidget(UPATStatusComponent* InStatusComponent)
{
	OnMaxHPChange(InStatusComponent->GetMaxHP());
	OnCurrentHPChange(InStatusComponent->GetCurrentHP());
}

void UUW_HPText::OnMaxHPChange(float InMaxHP)
{
	MaxHPText->SetText(FText::FromString(FString::SanitizeFloat(InMaxHP)));
}

void UUW_HPText::OnCurrentHPChange(float InCurrentHP)
{
	CurrentHPText->SetText(FText::FromString(FString::SanitizeFloat(InCurrentHP)));
}

