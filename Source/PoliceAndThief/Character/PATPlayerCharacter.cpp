// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/PATPlayerCharacter.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Gimmick/PATAlarmTrap.h"
#include "Net/UnrealNetwork.h"
#include "Components/CapsuleComponent.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/GameStateBase.h"
#include "EngineUtils.h"
#include "Component/PAtStatusComponent.h"
#include "Component/PATHPTextWidgetComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Controller/PATPlayerController.h"
#include "GameState/PATGameStateBase.h"
#include "PlayerState/PATPlayerState.h"

APATPlayerCharacter::APATPlayerCharacter()
	: bCanAttack(true)
	, MeleeAttackMontagePlayTime(0.f)
	, LastStartMeleeAttackTime(0.f)
	, MeleeAttackTimeDifference(0.f)
	, MinAllowedTimeForMeleeAttack(0.02f)
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bUseControllerDesiredRotation = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->TargetArmLength = 400.f;
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->SetupAttachment(GetRootComponent());

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->bUsePawnControlRotation = false;
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);

	StatusComponent = CreateDefaultSubobject<UPATStatusComponent>(TEXT("StatusComponent"));


}

void APATPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);

	EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::HandleMoveInput);

	EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &ThisClass::HandleLookInput);

	EIC->BindAction(JumpAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
	EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

	EIC->BindAction(LandMineAction, ETriggerEvent::Started, this, &ThisClass::HandleLandMineInput);

	EIC->BindAction(MeleeAttackAction, ETriggerEvent::Started, this, &ThisClass::HandleMeleeAttackInput);
}

void APATPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocallyControlled() == true)
	{
		APlayerController* PC = Cast<APlayerController>(GetController());
		checkf(IsValid(PC) == true, TEXT("PlayerController is invalid."));

		UEnhancedInputLocalPlayerSubsystem* EILPS = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
		checkf(IsValid(EILPS) == true, TEXT("EnhancedInputLocalPlayerSubsystem is invalid."));

		EILPS->AddMappingContext(InputMappingContext, 0);
	}

	if (IsValid(MeleeAttackMontage) == true)
	{
		MeleeAttackMontagePlayTime = MeleeAttackMontage->GetPlayLength();
	}

	StatusComponent->OnOutOfCurrentHP.AddUObject(this, &ThisClass::OnDeath);
}

void APATPlayerCharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, CurrentAimPitch);
	DOREPLIFETIME(ThisClass, bCanAttack);
	DOREPLIFETIME(ThisClass, TrapCount);
}

void APATPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsValid(GetController()) == true)
	{
		PreviousAimPitch = CurrentAimPitch;

		FRotator ControlRotation = GetController()->GetControlRotation();
		float NormalizedPitch = FRotator::NormalizeAxis(ControlRotation.Pitch);
		CurrentAimPitch = FMath::Clamp(NormalizedPitch, -90.0f, 90.0f);
	}

	if (IsLocallyControlled() == true && PreviousAimPitch != CurrentAimPitch)
	{
		ServerRPCUpdateAimValue(CurrentAimPitch);
	}
	
}

void APATPlayerCharacter::HandleMoveInput(const FInputActionValue& InValue)
{
	if (IsValid(Controller) == false)
	{
		UE_LOG(LogTemp, Error, TEXT("Controller is invalid."));
		return;
	}

	const FVector2D InMovementVector = InValue.Get<FVector2D>();

	const FRotator ControlRotation = Controller->GetControlRotation();
	const FRotator ControlYawRotation(0.0f, ControlRotation.Yaw, 0.0f);

	const FVector ForwardDirection = FRotationMatrix(ControlYawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(ControlYawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, InMovementVector.X);
	AddMovementInput(RightDirection, InMovementVector.Y);
}

void APATPlayerCharacter::HandleLookInput(const FInputActionValue& InValue)
{
	if (IsValid(Controller) == false)
	{
		UE_LOG(LogTemp, Error, TEXT("Controller is invalid."));
		return;
	}

	const FVector2D InLookVector = InValue.Get<FVector2D>();

	AddControllerYawInput(InLookVector.X);
	AddControllerPitchInput(InLookVector.Y);
}

void APATPlayerCharacter::HandleLandMineInput(const FInputActionValue& InValue)
{
	if (IsLocallyControlled() == true)
	{
		ServerRPCSpawnLandMine();
	}
}

void APATPlayerCharacter::HandleMeleeAttackInput(const FInputActionValue& InValue)
{

	EPlayerRole MyRole = GetPlayerRole();

	if (MyRole != EPlayerRole::Police)
	{
		// (선택 사항) 도둑이 공격 버튼을 누르면 "도둑은 공격할 수 없습니다!" 같은 알림을 띄울 수도 있습니다.
		// if (IsLocallyControlled()) { ... 알림 표시 ... }
		return;
	}
	
	if (true == bCanAttack && GetCharacterMovement()->IsFalling() == false)
	{
		ServerRPCMeleeAttack(GetWorld()->GetGameState()->GetServerWorldTimeSeconds());

		if (HasAuthority() == false && IsLocallyControlled() == true)
		{
			PlayMeleeAttackMontage();
		}
	}
}

float APATPlayerCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	UKismetSystemLibrary::PrintString(GetWorld(), FString::Printf(TEXT("TakeDamage: %f"), DamageAmount), true, true, FLinearColor::Red, 5.f);

	APATPlayerCharacter* AttackerCharacter = Cast<APATPlayerCharacter>(DamageCauser);
	if (IsValid(AttackerCharacter) && AttackerCharacter->GetPlayerRole() == EPlayerRole::Police)
	{
		if (GetPlayerRole() == EPlayerRole::Thief)
		{
			DamageAmount = StatusComponent->GetMaxHP(); 
            
		}
		else if (GetPlayerRole() == EPlayerRole::Citizen)
		{
			DamageAmount = StatusComponent->GetMaxHP();
             
			if (HasAuthority())
			{
				APATGameStateBase* GS = GetWorld()->GetGameState<APATGameStateBase>();
				if (GS)
				{
					GS->PoliceLives--; // 목숨 감소
				}
			}
		}
	}

	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
    
	APATGameStateBase* PATGameState = Cast<APATGameStateBase>(UGameplayStatics::GetGameState(this));
	if (IsValid(PATGameState) == true && PATGameState->MatchState == EMatchState::Playing)
	{
		StatusComponent->ApplyDamage(ActualDamage);
	}
	return ActualDamage;
}

void APATPlayerCharacter::CheckMeleeAttackHit()
{
	if (IsLocallyControlled() == true)
	{
		TArray<FHitResult> OutHitResults;
		TSet<ACharacter*> DamagedCharacters;
		FCollisionQueryParams Params(NAME_None, false, this);

		const float MeleeAttackRange = 50.f;
		const float MeleeAttackRadius = 50.f;
		const FVector Forward = GetActorForwardVector();
		const FVector Start = GetActorLocation() + Forward * GetCapsuleComponent()->GetScaledCapsuleRadius();
		const FVector End = Start + GetActorForwardVector() * MeleeAttackRange;

		bool bIsHitDetected = GetWorld()->SweepMultiByChannel(OutHitResults, Start, End, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(MeleeAttackRadius), Params);
		if (OutHitResults.IsEmpty() == false)
		{
			for (auto const& OutHitResult : OutHitResults)
			{
				ACharacter* DamagedCharacter = Cast<ACharacter>(OutHitResult.GetActor());
				if (IsValid(DamagedCharacter) == true)
				{
					DamagedCharacters.Add(DamagedCharacter);
				}
			}

			FDamageEvent DamageEvent;
			for (auto const& DamagedCharacter : DamagedCharacters)
			{
				ServerRPCPerformMeleeHit(DamagedCharacter, GetWorld()->GetGameState()->GetServerWorldTimeSeconds());
			}
		}

		FColor DrawColor = bIsHitDetected ? FColor::Green : FColor::Red;
		DrawDebugMeleeAttack(DrawColor, Start, End, Forward);
	}
}

void APATPlayerCharacter::OnDeath()
{
	APATPlayerController* PlayerController = GetController<APATPlayerController>();
	if (IsValid(PlayerController) == true && HasAuthority() == true)
	{
		PlayerController->OnCharacterDead();
	}
}

void APATPlayerCharacter::DrawDebugMeleeAttack(const FColor& DrawColor, FVector TraceStart, FVector TraceEnd, FVector Forward)
{
	const float MeleeAttackRange = 50.f;
	const float MeleeAttackRadius = 50.f;
	FVector CapsuleOrigin = TraceStart + (TraceEnd - TraceStart) * 0.5f;
	float CapsuleHalfHeight = MeleeAttackRange * 0.5f;
	DrawDebugCapsule(GetWorld(), CapsuleOrigin, CapsuleHalfHeight, MeleeAttackRadius, FRotationMatrix::MakeFromZ(Forward).ToQuat(), DrawColor, false, 5.0f);
}

void APATPlayerCharacter::ServerRPCMeleeAttack_Implementation(float InStartMeleeAttackTime)
{

	MeleeAttackTimeDifference = GetWorld()->GetTimeSeconds() - InStartMeleeAttackTime;

	MeleeAttackTimeDifference = FMath::Clamp(MeleeAttackTimeDifference, 0.f, MeleeAttackMontagePlayTime);

	if (KINDA_SMALL_NUMBER < MeleeAttackMontagePlayTime - MeleeAttackTimeDifference)
	{


		bCanAttack = false;
		OnRep_CanAttack();

		FTimerHandle TimerHandle;
		GetWorld()->GetTimerManager().SetTimer(TimerHandle, FTimerDelegate::CreateLambda([&]()
			{
				bCanAttack = true;
				OnRep_CanAttack();
			}), MeleeAttackMontagePlayTime - MeleeAttackTimeDifference, false, -1.f);
	}

	LastStartMeleeAttackTime = InStartMeleeAttackTime;
	PlayMeleeAttackMontage();

	for (APlayerController* PlayerController : TActorRange<APlayerController>(GetWorld()))
	{
		if (IsValid(PlayerController) == true && GetController() != PlayerController) 
		{
			APATPlayerCharacter* OtherPlayerCharacter = Cast<APATPlayerCharacter>(PlayerController->GetPawn());
			if (OtherPlayerCharacter)
			{
				OtherPlayerCharacter->ClientRPCPlayMeleeAttackMontage(this);
			}
		}
	}
}

bool APATPlayerCharacter::ServerRPCMeleeAttack_Validate(float InStartMeleeAttackTime)
{
	if (LastStartMeleeAttackTime == 0.0f)
	{
		return true;
	}

	return (MeleeAttackMontagePlayTime - 0.1f) < (InStartMeleeAttackTime - LastStartMeleeAttackTime);

}

void APATPlayerCharacter::MulticastRPCMeleeAttack_Implementation()
{
	if (HasAuthority() == false && IsLocallyControlled() == false)
	{
		PlayMeleeAttackMontage();
	}
}

void APATPlayerCharacter::OnRep_CanAttack()
{
	if (bCanAttack == true)
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	else
	{
		GetCharacterMovement()->SetMovementMode(MOVE_None);
	}
}

void APATPlayerCharacter::PlayMeleeAttackMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (IsValid(AnimInstance) == true)
	{
		AnimInstance->StopAllMontages(0.f);
		AnimInstance->Montage_Play(MeleeAttackMontage);
	}
}

void APATPlayerCharacter::ClientRPCPlayMeleeAttackMontage_Implementation(APATPlayerCharacter* InTargetCharacter)
{
	if (IsValid(InTargetCharacter) == true)
	{
		InTargetCharacter->PlayMeleeAttackMontage();
	}
}

void APATPlayerCharacter::ServerRPCPerformMeleeHit_Implementation(ACharacter* InDamagedCharacters, float InCheckTime)
{
	if (IsValid(InDamagedCharacters) == true)
	{
		const float MeleeAttackDamage = 10.f;
		FDamageEvent DamageEvent;
		InDamagedCharacters->TakeDamage(MeleeAttackDamage, DamageEvent, GetController(), this);
	}
}

bool APATPlayerCharacter::ServerRPCPerformMeleeHit_Validate(ACharacter* InDamagedCharacters, float InCheckTime)
{
	return MinAllowedTimeForMeleeAttack < (InCheckTime - LastStartMeleeAttackTime);
}

void APATPlayerCharacter::ServerRPCUpdateAimValue_Implementation(const float& InAimPitchValue)
{
	CurrentAimPitch = InAimPitchValue;
}

void APATPlayerCharacter::ServerRPCSpawnLandMine_Implementation()
{
	if (GetPlayerRole() != EPlayerRole::Police) return;
	
	// 2. 개수 체크 및 차감
	if (TryConsumeTrap())
	{
		if (IsValid(LandMineClass))
		{
			FVector SpawnedLocation = (GetActorLocation() + GetActorForwardVector() * 300.f) - FVector(0.f, 0.f, 90.f);
			APATAlarmTrap* SpawnedLandMine = GetWorld()->SpawnActor<APATAlarmTrap>(LandMineClass, SpawnedLocation, FRotator::ZeroRotator);
            
			// 트랩 주인 설정 (중요: 이걸로 팀 구분 가능)
			SpawnedLandMine->SetOwner(this);
			SpawnedLandMine->InitializeTrap(this); // 트랩 초기화 함수 호출
		}
	}

}

bool APATPlayerCharacter::ServerRPCSpawnLandMine_Validate()
{
	return true;
}

EPlayerRole APATPlayerCharacter::GetPlayerRole() const
{
	APATPlayerState* PATPS = GetPlayerState<APATPlayerState>();
	return PATPS ? PATPS->PlayerRole : EPlayerRole::None;
}

void APATPlayerCharacter::OnPlayerRoleChanged(EPlayerRole NewRole)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp) return;

	switch (NewRole)
	{
	case EPlayerRole::Police:
		if (PoliceMesh)
			MeshComp->SetSkeletalMesh(PoliceMesh);
		break;
	case EPlayerRole::Thief:
		if (ThiefMesh)
			MeshComp->SetSkeletalMesh(ThiefMesh);
		break;
	default:
		break;
	}
}

void APATPlayerCharacter::ApplyRoleMovementSpeed(EPlayerRole NewRole)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move) return;

	switch (NewRole)
	{
	case EPlayerRole::Police:
		Move->MaxWalkSpeed = PoliceWalkSpeed;
		break;
	case EPlayerRole::Thief:
		Move->MaxWalkSpeed = ThiefWalkSpeed;
		break;
	default:
		break;
	}
}

void APATPlayerCharacter::ApplySpeedBuff(float SpeedIncrease, float Duration)
{
	// 서버에서만 실행되도록 보장
	if (HasAuthority())
	{
		GetCharacterMovement()->MaxWalkSpeed += SpeedIncrease;
        
		// Duration 초 후에 ResetSpeed 함수를 호출하도록 타이머 설정
		GetWorld()->GetTimerManager().SetTimer(SpeedBuffTimerHandle, this, &APATPlayerCharacter::ResetSpeed, Duration, false);

		UE_LOG(LogTemp, Log, TEXT("Speed Buff Applied! New Speed: %f"), GetCharacterMovement()->MaxWalkSpeed);
	}
}

void APATPlayerCharacter::ResetSpeed()
{
	if (HasAuthority())
	{
		// 원래 속도로 복원 (기본값 600.f 또는 별도 변수로 관리)
		float DefaultSpeed = 600.0f; 
		GetCharacterMovement()->MaxWalkSpeed = DefaultSpeed;

		UE_LOG(LogTemp, Log, TEXT("Speed Buff Expired. Speed reset to %f"), DefaultSpeed);
	}
}

void APATPlayerCharacter::AddTrapCount(int32 Amount)
{
	if (HasAuthority())
	{
		TrapCount = FMath::Clamp(TrapCount + Amount, 0, MaxTrapCount);
	}
}

bool APATPlayerCharacter::TryConsumeTrap()
{
	if (HasAuthority() && TrapCount > 0)
	{
		TrapCount--;
		return true;
	}
	return false;
}