// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enum/PATCoreTypes.h"
#include "GameFramework/GameModeBase.h"
#include "PATGameModeBase.generated.h"

class APATPlayerController;
class APATSpawnArea;
class APATAICharacter;
/**
 * 
 */
UCLASS()
class POLICEANDTHIEF_API APATGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	virtual void PostLogin(APlayerController* NewPlayer) override;

	virtual void Logout(AController* Exiting) override;

	virtual void BeginPlay() override;

	void OnCharacterDead(APATPlayerController* InController);

private:
	UFUNCTION()
	void OnMainTimerElapsed();

	void NotifyToAllPlayer(const FString& NotificationString);
	
	void EndGameWithWinner(EPlayerRole WinnerRole);
	void CheckPoliceLives(int32 CurrentLives);

public:
	FTimerHandle MainTimerHandle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 WaitingTime = 15;

	int32 RemainWaitingTimeForPlaying = 15;

	int32 MinimumPlayerCountForPlaying = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GameRule")
	int32 GameTimeLimit = 60;

	int32 RemainGameTime = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 EndingTime = 15;

	int32 RemainWaitingTimeForEnding = 15;

	UPROPERTY()
	APATSpawnArea* PoliceArea;

	UPROPERTY()
	APATSpawnArea* ThiefArea;

	UPROPERTY()
	APATSpawnArea* CitizenArea;

	void FindSpawnAreas();
	
	void StartMatchPositions();
	
	void SpawnCitizens();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	TSubclassOf<AActor> SpeedItemClass;   // 신발 버프 박스 BP

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item")
	TSubclassOf<AActor> TrapItemClass;    // 수갑(=트랩 스택 증가) 버프 박스 BP

	FTimerHandle ItemSpawnTimerHandle;
	void SpawnItemsPeriodically();
	bool IsLocationInWall(const FVector& Loc, float Radius, float HalfHeight);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TArray<TObjectPtr<APATPlayerController>> AlivePlayerControllers;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TArray<TObjectPtr<APATPlayerController>> DeadPlayerControllers;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Citizen")
	int32 NumCitizensToSpawn = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Citizen")
	TSubclassOf<APATAICharacter> CitizenClass;

};
