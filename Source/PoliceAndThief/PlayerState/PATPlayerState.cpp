// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerState/PATPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "PoliceAndThief.h"
#include "Character/PATPlayerCharacter.h"

APATPlayerState::APATPlayerState()
{
	PlayerRole = EPlayerRole::None;
}

void APATPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(APATPlayerState, PlayerRole);
}

void APATPlayerState::OnRep_PlayerRole()
{ 
	APawn* Pawn = GetPawn();
	APATPlayerCharacter* Character = Cast<APATPlayerCharacter>(Pawn);
	if (Character)
	{
		Character->OnPlayerRoleChanged(PlayerRole);
		Character->ApplyRoleMovementSpeed(PlayerRole);   // 이동속도 변경

	}
	// 역할이 변경되었을 때 로그 출력
	switch (PlayerRole)
	{
	case EPlayerRole::Police:
		PAT_LOG_NET(LogPATNet, Log, TEXT("PlayerState: I am the Police!"));
		break;
	case EPlayerRole::Thief:
		PAT_LOG_NET(LogPATNet, Log, TEXT("PlayerState: I am the Thief!"));
		break;
	default:
		break;
	}
}
