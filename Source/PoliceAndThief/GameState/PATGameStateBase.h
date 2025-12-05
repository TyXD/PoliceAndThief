// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "PATGameStateBase.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnPoliceLivesChanged, int32); // 델리게이트 정의

UENUM(BlueprintType)
enum class EMatchState : uint8
{
	None,
	Waiting,
	Playing,
	Ending,
	End
};
/**
 * 
 */
UCLASS()
class POLICEANDTHIEF_API APATGameStateBase : public AGameStateBase
{
	GENERATED_BODY()
	
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	FOnPoliceLivesChanged OnPoliceLivesChanged; // 인스턴스

	void DecreasePoliceLives();

public:
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly)
	int32 AlivePlayerControllerCount = 0;

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly)
	EMatchState MatchState = EMatchState::Waiting;

	UPROPERTY(ReplicatedUsing = OnRep_PoliceLives, BlueprintReadOnly, Category = "GameRule")
	int32 PoliceLives = 3;

	UFUNCTION()
	void OnRep_PoliceLives();
};
