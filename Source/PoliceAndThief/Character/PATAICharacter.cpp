// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/PATAICharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameMode/PATGameModeBase.h"
#include "Components/StateTreeComponent.h"
#include "GameState/PATGameStateBase.h"
#include "Character/PATPlayerCharacter.h"

APATAICharacter::APATAICharacter()
{
	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationYaw = false;

	StateTreeComponent = CreateDefaultSubobject<UStateTreeComponent>(TEXT("StateTreeComponent"));
    
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void APATAICharacter::BeginPlay()
{
	Super::BeginPlay();
	StateTreeComponent->StartLogic();  // 강제 시작
	UE_LOG(LogTemp, Warning, TEXT("Citizen StateTree StartLogic called"));
}

void APATAICharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, PlayerRole);
}

float APATAICharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (HasAuthority() == false)
	{
		return 0.0f;
	}

	APATPlayerCharacter* Attacker = Cast<APATPlayerCharacter>(DamageCauser);
	if (IsValid(Attacker) && Attacker->GetPlayerRole() == EPlayerRole::Police)
	{
		APATGameStateBase* GS = GetWorld()->GetGameState<APATGameStateBase>();
		if (IsValid(GS))
		{
			GS->DecreasePoliceLives(); 
		}
        
		UE_LOG(LogTemp, Warning, TEXT("Citizen killed by Police! Penalty applied."));
	}

	Destroy(); 
    
	return DamageAmount;
}