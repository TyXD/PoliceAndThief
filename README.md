# PoliceAndThief – 구현 기능 정리

***

## 1. 매치 흐름 / 게임 규칙

최소 인원 충족 시 **대기 타이머**가 줄어든 뒤 게임이 시작됩니다.  
게임 시작 시 **1명은 경찰, 나머지는 도둑**으로 자동 배정됩니다.  
제한 시간 안에 **도둑이 모두 잡히면 경찰 승리**, 시간이 다 되거나 경찰 목숨이 0이 되면 도둑 승리입니다.  
게임 종료 후 **엔딩 시간**을 가진 뒤, 같은 맵으로 다시 로드되어 새 게임을 시작할 수 있습니다.

### 핵심 클래스: `APATGameModeBase`

- `EMatchState MatchState` – 현재 매치 상태 (`Waiting → Playing → Ending`).
- `int32 MinimumPlayerCountForPlaying` – 게임 시작에 필요한 최소 인원.
- `int32 WaitingTime` / `RemainWaitingTimeForPlaying` – 대기 시간 설정 및 남은 대기 시간.
- `int32 GameTimeLimit` / `RemainGameTime` – 게임 제한 시간 및 남은 게임 시간.
- `int32 EndingTime` / `RemainWaitingTimeForEnding` – 엔딩 대기 시간 설정 및 남은 엔딩 시간.
- `TArray<APATPlayerController*> AlivePlayerControllers` – 현재 살아있는 플레이어 목록.
- `TArray<APATPlayerController*> DeadPlayerControllers` – 사망한 플레이어 목록.

### 주요 함수

- `PostLogin(APlayerController*)` – 플레이어 접속 시 호출, Waiting 상태일 때만 AlivePlayerControllers에 추가.
- `Logout(AController*)` – 플레이어 퇴장 시 Alive 목록에서 제거하고 Dead 목록으로 이동.
- `OnMainTimerElapsed()` – 매 초 호출되어 MatchState에 따라 대기/플레이/엔딩 로직 처리.
- `NotifyToAllPlayer(const FString&)` – 모든 플레이어(Alive+Dead)에게 알림 문자열 전달.
- `EndGameWithWinner(EPlayerRole)` – 승리 역할을 받아 MatchState를 Ending으로 전환하고 결과 UI 표시.
- `CheckPoliceLives(int32)` – GameState의 경찰 목숨이 0 이하면 도둑 승리 처리.

### 대기 → 플레이 전환 시점 (OnMainTimerElapsed 내부)

1. `AlivePlayerControllers` 중 랜덤 1명을 `Police`, 나머지를 `Thief`로 배정.
2. `PS->PlayerRole` 설정 후 `OnRep_PlayerRole()` 직접 호출.
3. `SpawnCitizens()` – 시민 AI 스폰.
4. `StartMatchPositions()` – 경찰/도둑을 각자 스폰 영역의 랜덤 위치로 텔레포트.
5. `RemainGameTime = GameTimeLimit`, `MatchState = Playing`.

### 플레이 중 승패 판정

- 매 초 `AlivePlayerControllers` 중 `Thief` 수를 계산.
- `RemainGameTime <= 0` → 도둑 승리.
- `AliveThiefCount == 0` → 경찰 승리.
- `PoliceLives <= 0` → 도둑 승리 (CheckPoliceLives에서 처리).

### 엔딩 처리

- 승리 역할 기준으로 각 플레이어에게 `ClientRPCShowGameResultWidget()` 호출.
- 엔딩 대기 시간 후 `UGameplayStatics::OpenLevel(..., "listen")`으로 현재 맵 리로드.

***

## 2. 역할 / 캐릭터

각 플레이어는 `PlayerState.PlayerRole`로 **경찰/도둑/시민 역할**을 가집니다.  
역할이 바뀌면 캐릭터의 **스켈레톤 메쉬**가 경찰/도둑 전용 모델로 교체되고, **이동 속도**도 역할에 맞게 자동 조정됩니다.  
경찰은 **알람 트랩 개수(TrapCount)** 를 가지고, HUD에서 본인만 이 값을 볼 수 있습니다.

### `APATPlayerState`

- `EPlayerRole PlayerRole` – 현재 역할 (`None / Police / Thief / Citizen`), `ReplicatedUsing = OnRep_PlayerRole`.
- `OnRep_PlayerRole()` – 역할 변경 시 캐릭터의 `OnPlayerRoleChanged()`와 `ApplyRoleMovementSpeed()` 호출.

### `APATPlayerCharacter` – 역할별 메쉬/속도

- `USkeletalMesh* PoliceMesh` – 경찰 전용 스켈레톤 메쉬 (에디터에서 설정).
- `USkeletalMesh* ThiefMesh` – 도둑 전용 스켈레톤 메쉬 (에디터에서 설정).
- `float PoliceWalkSpeed = 650.f` – 경찰 기본 이동 속도.
- `float ThiefWalkSpeed = 600.f` – 도둑 기본 이동 속도.
- `OnPlayerRoleChanged(EPlayerRole)` – 역할에 따라 `GetMesh()->SetSkeletalMesh()` 호출.
- `ApplyRoleMovementSpeed(EPlayerRole)` – 역할에 따라 `CharacterMovement->MaxWalkSpeed` 설정.

### `APATPlayerCharacter` – 트랩 개수 관리

- `int32 TrapCount = 3` – 현재 보유 트랩 개수 (Replicated).
- `int32 MaxTrapCount = 3` – 최대 트랩 보유 가능 개수.
- `GetTrapCount() const` – HUD에서 트랩 개수를 읽기 위한 BlueprintPure Getter.
- `GetPlayerRole() const` – PlayerState에서 역할을 읽어 반환하는 BlueprintPure Getter.
- `AddTrapCount(int32 Amount)` – 서버에서만 실행, TrapCount를 Clamp하여 증가/감소.
- `TryConsumeTrap()` – 서버에서만 실행, TrapCount가 1 이상이면 1 감소 후 true 반환.

***

## 3. 시민 AI / 스폰 시스템

맵에 **박스 형태의 스폰 영역(APATSpawnArea)** 를 배치해 사용합니다.  
경찰용, 도둑용, 시민용 영역을 각각 하나씩 두면 됩니다.  
매치 시작 시 시민 영역 안에서 **여러 명의 시민 AI**가 랜덤 위치에 스폰되고,  
경찰과 도둑 플레이어는 각자 역할에 맞는 영역 안의 **랜덤 위치로 텔레포트**됩니다.  
스폰 영역 하나만으로 **넓은 범위 랜덤 스폰**이 가능하도록 설계했습니다.

### `APATSpawnArea`

- `ESpawnAreaType AreaType` – 영역 종류 (`Police / Thief / Citizen`), 에디터에서 설정.
- `UBoxComponent* Box` – 스폰 범위를 정의하는 박스 콜리전.
- `GetRandomPointInArea() const` – Box 중심에서 XY 랜덤 오프셋을 더한 위치 반환.

### `APATGameModeBase` – 스폰 영역 관리

- `APATSpawnArea* PoliceArea` – 경찰 스폰 영역 포인터.
- `APATSpawnArea* ThiefArea` – 도둑 스폰 영역 포인터.
- `APATSpawnArea* CitizenArea` – 시민/아이템 스폰 영역 포인터.
- `FindSpawnAreas()` – BeginPlay에서 호출, 레벨의 모든 APATSpawnArea를 찾아 AreaType별로 포인터 저장.

### `APATGameModeBase` – 시민 스폰

- `int32 NumCitizensToSpawn = 10` – 스폰할 시민 AI 수.
- `TSubclassOf<APATAICharacter> CitizenClass` – 시민 AI 블루프린트 클래스 (에디터에서 설정).
- `SpawnCitizens()` – CitizenArea 안에서 NumCitizensToSpawn만큼 시민 AI를 랜덤 위치에 스폰.

### `APATGameModeBase` – 플레이어 랜덤 배치

- `StartMatchPositions()` – AlivePlayerControllers를 순회하며, 역할에 맞는 영역의 랜덤 위치로 텔레포트.

***

## 4. 아이템 시스템

아이템은 **버프 박스(APATBuffBox)** 형태로 구현됩니다.  
주요 아이템:
- **SpeedBoost**: 도둑이 먹으면 일정 시간 동안 **이동 속도 증가**.
- **PoliceTrap**: 경찰이 먹으면 **보유 알람 트랩 개수 +1**.

GameMode에서 일정 주기로 **Citizen 영역 안에서 두 종류 아이템을 자동 스폰**합니다.  
원한다면 Overlap 검사로 **벽 안에 파묻히는 스폰 위치를 걸러낼 수 있도록** 확장 가능합니다.

### `APATGameModeBase` – 아이템 자동 스폰

- `TSubclassOf<AActor> SpeedItemClass` – 이속 버프 아이템 블루프린트 클래스 (에디터에서 설정).
- `TSubclassOf<AActor> TrapItemClass` – 트랩 개수 증가 아이템 블루프린트 클래스 (에디터에서 설정).
- `FTimerHandle ItemSpawnTimerHandle` – 아이템 주기 스폰용 타이머 핸들.
- `SpawnItemsPeriodically()` – BeginPlay에서 타이머로 등록, 일정 주기마다 CitizenArea 안에서 두 종류 아이템 스폰.

### 벽 충돌 방지 (선택 사항)

- `IsLocationInWall(FVector, float Radius, float HalfHeight)` – 해당 위치에 캡슐 형태로 Overlap 검사, 벽/지형과 겹치면 true 반환.
- `SpawnItemsPeriodically()` 내부에서 최대 N번 재시도하여 벽이 아닌 위치에만 스폰하도록 확장 가능.

***

## 5. 알람 트랩(경찰 전용 디버프)

경찰만 설치할 수 있는 **함정 오브젝트**입니다.  
기본 상태에서 **경찰에게만 보이고**, 도둑에게는 보이지 않습니다.  
도둑이 트랩의 충돌(BoxCollision)에 들어오면 트랩이 발동합니다.  
발동 시 트랩이 **모두에게 보이게** 바뀌고, 머티리얼이 변하면서 파티클/사운드가 재생됩니다.  
트랩은 **알람을 울린 뒤 일정 시간 후 자동 파괴**됩니다.

`bIsExploded`를 서버에서만 변경하고, RepNotify(`OnRep_IsExploded`)로 연출을 각 클라이언트에서 **로컬로 재생**하는 구조라, 네트워크 환경에서도 안정적으로 동작합니다.

### `APATAlarmTrap` – 복제 설정

- `bReplicates = true` – 액터 복제 활성화.
- `bAlwaysRelevant = true` – 거리 상관없이 모든 클라이언트에 항상 복제.
- `uint8 bIsExploded : 1` – 트랩 발동 여부 (ReplicatedUsing = OnRep_IsExploded).

### `APATAlarmTrap` – 컴포넌트

- `USceneComponent* SceneRoot` – 루트 컴포넌트.
- `UBoxComponent* BoxCollision` – 트리거용 박스 충돌, 실제 발동 판정 담당.
- `UStaticMeshComponent* Mesh` – 시각용 메쉬, `NoCollision` 설정으로 충돌 없음.
- `UParticleSystemComponent* Particle` – 발동 시 재생할 파티클, `AutoActivate = false`.
- `USoundBase* AlarmSound` – 발동 시 재생할 사운드 큐.
- `UMaterial* ExplodedMaterial` – 발동 시 변경할 머티리얼.

### `APATAlarmTrap` – 가시성

- `InitializeTrap(APATPlayerCharacter*)` – 서버에서 호출, 기본 Hidden 설정 후 MulticastRPCSetVisibilityByRole() 호출.
- `MulticastRPCSetVisibilityByRole()` – 모든 클라이언트에서 SetVisibilityBasedOnLocalRole() 실행.
- `SetVisibilityBasedOnLocalRole()` – bIsExploded가 true면 모두에게 Visible, 아니면 로컬 플레이어가 경찰일 때만 Visible.

### `APATAlarmTrap` – 발동 로직

- `OnLandMineBeginOverlap(AActor*, AActor*)` – 서버에서만 실행, 도둑이 밟으면 bIsExploded = true 설정 후 ActivateTrapEffects() 호출, 10초 후 DestroyTrap() 예약.
- `OnRep_IsExploded()` – 클라이언트에서 bIsExploded가 true로 바뀔 때 ActivateTrapEffects() 실행.

### `APATAlarmTrap` – 연출 효과

- `ActivateTrapEffects()` – SetActorHiddenInGame(false), 머티리얼 변경, 파티클 Activate, PlaySoundAtLocation으로 사운드 재생.
- `DestroyTrap()` – 서버에서만 Destroy() 호출.

***

## 6. HUD / UI

상단 Notification에는 `"Time Left: X | Thief Alive: Y"` 형식으로 **남은 시간과 살아있는 도둑 수**를 표시합니다.  
줄바꿈으로 **자신의 역할(Role: Police/Thief)** 도 함께 보여줍니다.

트랩 개수 표시는 인게임 HUD 위젯이 **로컬 플레이어 캐릭터**에서 `GetPlayerRole()`과 `GetTrapCount()`를 호출해 값을 가져옵니다.  
역할이 경찰일 때만 `"Trap: N / 3"` 텍스트가 보이고, 다른 역할일 때는 숨겨집니다.  
C++ Getter를 통해 접근하여, 멤버 변수 직접 접근으로 인한 런타임 오류를 방지했습니다.

### 알림 문자열 생성 (OnMainTimerElapsed 내부)

- `AlivePlayerControllers`를 순회하며 `Thief` 역할 수를 계산.
- `"Time Left: %d | Thief Alive: %d"` 형식으로 기본 문자열 생성.
- 각 플레이어에게 역할 문자열(`"Police"` 또는 `"Thief"`)을 줄바꿈으로 추가하여 `NotificationText`에 설정.

### `APATPlayerCharacter` – HUD용 Getter

- `GetTrapCount() const` – TrapCount 값을 반환하는 BlueprintPure 함수.
- `GetPlayerRole() const` – PlayerState에서 PlayerRole을 읽어 반환하는 BlueprintPure 함수.

### `WBP_IngameHUD` – 트랩 개수 표시 (Blueprint)

- `Get_TrapCountTextBox_Text()` 함수:
  1. `GetOwningPlayer` → `GetPawn` → `Cast to BP_PlayerCharacter`.
  2. 캐스트 성공 시 `GetPlayerRole()` 호출 → `Switch on EPlayerRole`.
  3. **Police**: `SetVisibility(Visible)`, `GetTrapCount()` → `FormatText("Trap: {0} / 3")` → Return.
  4. **Thief / Citizen / None**: `SetVisibility(Hidden)`.

**주의**: 멤버 변수 `TrapCount` 직접 Get 노드 대신, **`GetTrapCount()` 함수 노드**를 사용해야 "missing property" 런타임 오류가 발생하지 않습니다.

***

## 7. 기타 설계 포인트

- **서버 권한 구조**: 역할/상태 변경은 모두 서버에서만 처리하고, 연출(메쉬 변경, 사운드, 파티클)은 RepNotify나 Multicast로 클라이언트에 동기화.

- **레벨 작업 최소화**: 스폰 위치, 아이템, 트랩 등은 하나의 영역/액터만 배치해도 랜덤 처리가 가능하도록 설계.

- **경찰/도둑 속도 차이**: 경찰은 도둑보다 기본 이동 속도가 약간 빠르게 설정되어 추격전이 자연스럽게 진행.

- **트랩 Mesh 충돌 제거**: 알람 트랩의 Mesh 컴포넌트는 `NoCollision` 설정, 실제 트리거는 BoxCollision만 담당. 플레이어가 트랩 위를 밟을 때 걸려서 멈추는 일 없이 자연스럽게 지나감.

- **스폰 위치 필터링**: 아이템/시민이 공중에 스폰되는 건 허용하되, 벽 안에 파묻히는 경우는 Overlap 체크로 걸러낼 수 있도록 확장 가능.
