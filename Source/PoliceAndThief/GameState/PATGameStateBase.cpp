// Fill out your copyright notice in the Description page of Project Settings.


#include "GameState/PATGameStateBase.h"
#include "Net/UnrealNetwork.h"

void APATGameStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, AlivePlayerControllerCount);
	DOREPLIFETIME(ThisClass, MatchState);
	DOREPLIFETIME(ThisClass, PoliceLives);

}

void APATGameStateBase::DecreasePoliceLives()
{
	if (HasAuthority() == true)
	{
		PoliceLives--;
		OnPoliceLivesChanged.Broadcast(PoliceLives); // 알림 발송!
	}
}

void APATGameStateBase::OnRep_PoliceLives()
{
	UE_LOG(LogTemp, Log, TEXT("Police Lives Updated: %d"), PoliceLives);
}
