// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/PATHPTextWidgetComponent.h"

#include "UI/UW_HPText.h"

void UPATHPTextWidgetComponent::InitWidget()
{
	Super::InitWidget();

	UUW_HPText* HPText = Cast<UUW_HPText>(GetWidget());
	if (IsValid(HPText) == true)
	{
		HPText->SetOwningActor(GetOwner());
	}
}
