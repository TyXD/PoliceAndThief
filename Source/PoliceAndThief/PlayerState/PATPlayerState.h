// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Enum/PATCoreTypes.h"
#include "PATPlayerState.generated.h"

/**
 * 
 */
UCLASS()
class POLICEANDTHIEF_API APATPlayerState : public APlayerState
{
	GENERATED_BODY()
	
public:
	APATPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing = OnRep_PlayerRole, BlueprintReadOnly, Category = "Role")
	EPlayerRole PlayerRole;

	UFUNCTION()
	void OnRep_PlayerRole();
};
