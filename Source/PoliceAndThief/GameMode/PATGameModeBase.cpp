// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/PATGameModeBase.h"

#include "Character/PATPlayerCharacter.h"
#include "Controller/PATPlayerController.h"
#include "GameState/PATGameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "PlayerState/PATPlayerState.h"
#include "Spawn/PATSpawnArea.h"
#include "Character/PATAICharacter.h"

void APATGameModeBase::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	APATGameStateBase* DXGameState = GetGameState<APATGameStateBase>();
	if (IsValid(DXGameState) == false)
	{
		return;
	}

	if (DXGameState->MatchState != EMatchState::Waiting)
	{
		NewPlayer->SetLifeSpan(0.1f);
		return;
	}

	APATPlayerController* NewPlayerController = Cast<APATPlayerController>(NewPlayer);
	if (IsValid(NewPlayerController) == true)
	{
		AlivePlayerControllers.Add(NewPlayerController);

		NewPlayerController->NotificationText = FText::FromString(TEXT("Connected to the game server."));
	}
}

void APATGameModeBase::Logout(AController* Exiting)
{
	Super::Logout(Exiting);

	APATPlayerController* ExitingPlayerController = Cast<APATPlayerController>(Exiting);
	if (IsValid(ExitingPlayerController) == true && AlivePlayerControllers.Find(ExitingPlayerController) != INDEX_NONE)
	{
		AlivePlayerControllers.Remove(ExitingPlayerController);
		DeadPlayerControllers.Add(ExitingPlayerController);
	}
}

void APATGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	APATGameStateBase* GS = GetGameState<APATGameStateBase>();
	if (GS)
	{
		// "경찰 목숨 바뀌면 나한테 알려줘(CheckPoliceLives)" 라고 등록
		GS->OnPoliceLivesChanged.AddUObject(this, &ThisClass::CheckPoliceLives);
	}
	
	GetWorld()->GetTimerManager().SetTimer(MainTimerHandle, this, &ThisClass::OnMainTimerElapsed, 1.f, true);

	RemainWaitingTimeForPlaying = WaitingTime;

	RemainWaitingTimeForEnding = EndingTime;
	
	FindSpawnAreas();

}

void APATGameModeBase::OnCharacterDead(APATPlayerController* InController)
{
	if (IsValid(InController) == false || AlivePlayerControllers.Find(InController) == INDEX_NONE)
	{
		return;
	}

	InController->ClientRPCShowGameResultWidget(AlivePlayerControllers.Num());

	AlivePlayerControllers.Remove(InController);
	DeadPlayerControllers.Add(InController);
}

void APATGameModeBase::OnMainTimerElapsed()
{
	APATGameStateBase* DXGameState = GetGameState<APATGameStateBase>();
	if (IsValid(DXGameState) == false)
	{
		return;
	}

	switch (DXGameState->MatchState)
	{
	case EMatchState::None:
		break;
	case EMatchState::Waiting:
		{
			FString NotificationString = FString::Printf(TEXT(""));

			if (AlivePlayerControllers.Num() < MinimumPlayerCountForPlaying)
			{
				NotificationString = FString::Printf(TEXT("Wait another players for playing."));

				RemainWaitingTimeForPlaying = WaitingTime;
			}
			else
			{
				NotificationString = FString::Printf(TEXT("Wait %d seconds for playing."), RemainWaitingTimeForPlaying);

				--RemainWaitingTimeForPlaying;
			}

			if (RemainWaitingTimeForPlaying <= 0)
			{
				int32 PoliceIndex = FMath::RandRange(0, AlivePlayerControllers.Num() - 1);
          
				for (int32 i = 0; i < AlivePlayerControllers.Num(); ++i)
				{
					APATPlayerController* PC = AlivePlayerControllers[i];
					if (IsValid(PC))
					{
						APATPlayerState* PS = PC->GetPlayerState<APATPlayerState>();
						if (IsValid(PS))
						{
							if (i == PoliceIndex)
							{
								PS->PlayerRole = EPlayerRole::Police;
							}
							else
							{
								PS->PlayerRole = EPlayerRole::Thief;
							}
							PS->OnRep_PlayerRole();
						}
					}
				}
          
				RemainGameTime = GameTimeLimit; 
				NotificationString = FString::Printf(TEXT("Game Starts! Find the Thief!"));

				// ★ 여기서 시민 스폰
				SpawnCitizens();

				// ★ 여기서 경찰/도둑 랜덤 위치 재배치
				StartMatchPositions();

				GetWorld()->GetTimerManager().SetTimer(
					ItemSpawnTimerHandle, 
					this, 
					&ThisClass::SpawnItemsPeriodically, 
					10.f,           // 예: 10초마다
					true
				);
				DXGameState->MatchState = EMatchState::Playing;
			}
			
			NotifyToAllPlayer(NotificationString);
		
			break;
		}
	case EMatchState::Playing:
	{
		DXGameState->AlivePlayerControllerCount = AlivePlayerControllers.Num();
			
			int32 AliveThief = 0;

			for (auto PC : AlivePlayerControllers)
			{
				if (APATPlayerState* PS = PC->GetPlayerState<APATPlayerState>())
				{
					if (PS->PlayerRole == EPlayerRole::Thief)
						++AliveThief;
				}
			}
			
			FString NotificationString = FString::Printf(TEXT("Time Left: %d | Thief Alive: %d"), RemainGameTime, AliveThief);
			
			NotifyToAllPlayer(NotificationString);

			RemainGameTime--;
			
			if (RemainGameTime <= 0)
			{
				EndGameWithWinner(EPlayerRole::Thief); 
				return;
			}
			bool bAnyThiefAlive = false;
			for (auto PC : AlivePlayerControllers)
			{
				APATPlayerState* PS = PC->GetPlayerState<APATPlayerState>();
				if (PS && PS->PlayerRole == EPlayerRole::Thief)
				{
					bAnyThiefAlive = true;
					break;
				}
			}

			if (!bAnyThiefAlive)
			{
				EndGameWithWinner(EPlayerRole::Police);
			}

		break;
	}
	case EMatchState::Ending:
	{
		FString NotificationString = FString::Printf(TEXT("Waiting %d for returning to title."), RemainWaitingTimeForEnding);

		NotifyToAllPlayer(NotificationString);

		--RemainWaitingTimeForEnding;

		if (RemainWaitingTimeForEnding <= 0)
		{
			for (auto AliveController : AlivePlayerControllers)
			{
				AliveController->ClientRPCReturnToTitle();
			}
			for (auto DeadController : DeadPlayerControllers)
			{
				DeadController->ClientRPCReturnToTitle();
			}

			MainTimerHandle.Invalidate();

			FName CurrentLevelName = FName(UGameplayStatics::GetCurrentLevelName(this));
			UGameplayStatics::OpenLevel(this, CurrentLevelName, true, FString(TEXT("listen")));

			return;
		}

		break;
	}
	case EMatchState::End:
		break;
	default:
		break;
	}
}

void APATGameModeBase::NotifyToAllPlayer(const FString& NotificationString)
{
	for (auto AlivePlayerController : AlivePlayerControllers)
	{
		AlivePlayerController->NotificationText = FText::FromString(NotificationString);
	}

	for (auto DeadPlayerController : DeadPlayerControllers)
	{
		DeadPlayerController->NotificationText = FText::FromString(NotificationString);
	}
}

void APATGameModeBase::EndGameWithWinner(EPlayerRole WinnerRole)
{
	APATGameStateBase* DXGameState = GetGameState<APATGameStateBase>();
	if (DXGameState)
	{
		DXGameState->MatchState = EMatchState::Ending;
		// 승리자 정보를 GameState나 PlayerState에 저장해서 결과창에 띄울 수 있게 합니다.
		// 예: DXGameState->WinnerRole = WinnerRole;
	}

	// 결과 UI 표시 (기존 코드 활용/수정)
	for (auto PC : AlivePlayerControllers)
	{
		// 각 플레이어에게 승패 여부를 알려줌 (여기서는 등수 대신 승리 역할을 보냄)
		// ClientRPCShowGameResultWidget 함수를 수정해서 WinnerRole을 받도록 하면 좋습니다.
		// 임시로 1등/2등 로직을 유지한다면:
		APATPlayerState* PS = PC->GetPlayerState<APATPlayerState>();
		int32 Rank = (PS->PlayerRole == WinnerRole) ? 1 : 2;
		PC->ClientRPCShowGameResultWidget(Rank);
	}
    
	for (auto PC : DeadPlayerControllers)
	{
		APATPlayerState* PS = PC->GetPlayerState<APATPlayerState>();
		int32 Rank = (PS->PlayerRole == WinnerRole) ? 1 : 2;
		PC->ClientRPCShowGameResultWidget(Rank);
	}
}

void APATGameModeBase::CheckPoliceLives(int32 CurrentLives)
{
	if (CurrentLives <= 0)
	{
		EndGameWithWinner(EPlayerRole::Thief); // 게임 종료!
	}
}

void APATGameModeBase::FindSpawnAreas()
{
	TArray<AActor*> Areas;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APATSpawnArea::StaticClass(), Areas);

	for (AActor* A : Areas)
	{
		auto* Area = Cast<APATSpawnArea>(A);
		if (!Area) continue;

		switch (Area->AreaType)
		{
		case ESpawnAreaType::Police:  PoliceArea  = Area; break;
		case ESpawnAreaType::Thief:   ThiefArea   = Area; break;
		case ESpawnAreaType::Citizen: CitizenArea = Area; break;
		}
	}
}

void APATGameModeBase::StartMatchPositions()
{
	for (APlayerController* PC : AlivePlayerControllers)
	{
		auto* Char = Cast<APATPlayerCharacter>(PC->GetPawn());
		auto* PS   = PC->GetPlayerState<APATPlayerState>();
		if (!Char || !PS) continue;

		APATSpawnArea* Area = nullptr;
		if (PS->PlayerRole == EPlayerRole::Police) Area = PoliceArea;
		else if (PS->PlayerRole == EPlayerRole::Thief) Area = ThiefArea;

		if (!Area) continue;

		const FVector Loc = Area->GetRandomPointInArea();
		Char->SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void APATGameModeBase::SpawnCitizens()
{
	if (!CitizenArea || !CitizenClass) return;

	for (int32 i = 0; i < NumCitizensToSpawn; ++i)
	{
		const FVector Loc = CitizenArea->GetRandomPointInArea();
		GetWorld()->SpawnActor<APATAICharacter>(CitizenClass, Loc, FRotator::ZeroRotator);
	}
}

void APATGameModeBase::SpawnItemsPeriodically()
{
	if (!CitizenArea) return;

	auto SpawnOneItem = [&](TSubclassOf<AActor> ItemClass)
	{
		if (!ItemClass) return;

		const int32 MaxTry = 10;
		for (int32 i = 0; i < MaxTry; ++i)
		{
			FVector Loc = CitizenArea->GetRandomPointInArea();

			// 아이템 크기에 맞게 반경/높이 적당히 설정
			if (!IsLocationInWall(Loc, 30.f, 50.f))
			{
				GetWorld()->SpawnActor<AActor>(ItemClass, Loc, FRotator::ZeroRotator);
				break;
			}
		}
	};

	SpawnOneItem(SpeedItemClass);
	SpawnOneItem(TrapItemClass);
}

bool APATGameModeBase::IsLocationInWall(const FVector& Loc, float Radius, float HalfHeight)
{
	FCollisionShape Shape = FCollisionShape::MakeCapsule(Radius, HalfHeight);

	// "Wall" 같은 ObjectType/Channel을 하나 정해두고 그걸로만 체크
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ItemSpawn), false, nullptr);

	return GetWorld()->OverlapAnyTestByObjectType(
		Loc,
		FQuat::Identity,
		FCollisionObjectQueryParams(ECollisionChannel::ECC_WorldStatic), // 벽/지형
		Shape,
		Params
	);
}
