// Fill out your copyright notice in the Description page of Project Settings.


#include "Controller/PATAIController.h"
#include "Character/PATAICharacter.h"

APATAIController::APATAIController()
{

}

void APATAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	UE_LOG(LogTemp, Log, TEXT("PATAIController Possessed Citizen: %s"), *InPawn->GetName());
}
