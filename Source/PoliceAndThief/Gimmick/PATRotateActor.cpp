// Fill out your copyright notice in the Description page of Project Settings.


#include "Gimmick/PATRotateActor.h"

#include "Net/UnrealNetwork.h"
#include "Components/PointLightComponent.h"
#include "PoliceAndThief.h"
// Sets default values
APATRotateActor::APATRotateActor()
	: ServerRotationYaw(0.0f)
	, RotationSpeed(30.0f)
	, AccDeltaSecondSinceReplicated(0.0f)
	, NetCullDistance(1000.f)
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
	
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetRelativeLocation(FVector(-50.f, -50.f, 50.f));
	
	const static float BoxActorNetUpdatePeriod = 1.f;
	SetNetUpdateFrequency(BoxActorNetUpdatePeriod);
	NetUpdatePeriod = 1/GetNetUpdateFrequency();
	
	SetNetCullDistanceSquared(NetCullDistance * NetCullDistance);
	
	PointLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PointLight"));
	PointLight->SetupAttachment(SceneRoot);
	
	//SetNetDormancy(DORM_Initial);

}

// Called when the game starts or when spawned
void APATRotateActor::BeginPlay()
{
	Super::BeginPlay();
	
	PAT_LOG_ROLE(LogPATNet, Log, TEXT(""));
	
	if (HasAuthority() == true)
	{
		FTimerHandle TimerHandle01;
		GetWorld()->GetTimerManager().SetTimer(TimerHandle01, FTimerDelegate::CreateLambda(
			[&]() -> void
			{
				float RandomR = FMath::FRandRange(0.f, 1.f);
				float RandomG = FMath::FRandRange(0.f, 1.f);
				float RandomB = FMath::FRandRange(0.f, 1.f);
				ServerLightColor = FLinearColor(RandomR, RandomG, RandomB, 1.f);
				OnRep_ServerLightColor();
			}), 1.f, true
			);
		
		/*
		*FTimerHandle TimerHandle02;
		GetWorld()->GetTimerManager().SetTimer(TimerHandle02, FTimerDelegate::CreateLambda(
			[&]() -> void
			{
				FlushNetDormancy();
			}), 5.f, false
			);
		 */
		
	}
	
}

void APATRotateActor::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ThisClass, ServerRotationYaw);
	//DOREPLIFETIME(ThisClass, ServerLightColor);
	DOREPLIFETIME_CONDITION(ThisClass, ServerLightColor, COND_InitialOnly);
}

void APATRotateActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	if (HasAuthority() == true)
	{
		AddActorLocalRotation(FRotator(0.f, RotationSpeed * DeltaSeconds, 0.f));
		ServerRotationYaw = RootComponent->GetComponentRotation().Yaw;
	}
	else
	{
		if (NetUpdatePeriod < KINDA_SMALL_NUMBER)
		{
			return;
		}
		
		AccDeltaSecondSinceReplicated += DeltaSeconds;
		const float LerpRatio = FMath::Clamp(AccDeltaSecondSinceReplicated / NetUpdatePeriod, 0.f, 1.f);
		
		const float NextServerRotationYaw = ServerRotationYaw + RotationSpeed * NetUpdatePeriod;
		
		const float EstimatedClientRotationYaw = FMath::Lerp(ServerRotationYaw, NextServerRotationYaw, LerpRatio);
		SetActorRotation(FRotator(0.f, EstimatedClientRotationYaw, 0.f));
		
		DrawDebugSphere(GetWorld(), GetActorLocation(), NetCullDistance/ 2.f, 16, FColor::Green, false, -1.f);
	}
}

bool APATRotateActor::IsNetRelevantFor(const AActor* RealViewer, const AActor* ViewTarget, const FVector& SrcLocation) const
{
	bool bIsRelevant = Super::IsNetRelevantFor(RealViewer, ViewTarget, SrcLocation);
	
	if (bIsRelevant == false)
	{
		PAT_LOG_NET(LogPATNet, Log, TEXT("%s is not relevant for(%s, %s)"), *GetName(), *RealViewer->GetName(), *ViewTarget->GetName());
	}
	return bIsRelevant;
}

void APATRotateActor::OnRep_ServerRotationYaw()
{
	PAT_LOG_NET(LogPATNet, Log, TEXT("OnRep_ServerRotationYaw(): %f"), ServerRotationYaw);
	
	SetActorRotation(FRotator(0.f, ServerRotationYaw, 0.f));
	
	AccDeltaSecondSinceReplicated = 0.f;
}

void APATRotateActor::OnRep_ServerLightColor()
{
	if (HasAuthority() == false)
	{
		PAT_LOG_NET(LogPATNet, Log, TEXT("OnRep_ServerLightColor(): %s"), *ServerLightColor.ToString());
	}
	
	PointLight->SetLightColor(ServerLightColor);
}


