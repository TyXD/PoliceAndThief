// Fill out your copyright notice in the Description page of Project Settings.

#include "Gimmick/PATAlarmTrap.h"
#include "Components/BoxComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Particles/ParticleSystemComponent.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "Character/PATPlayerCharacter.h"
#include "Enum/PATCoreTypes.h"

APATAlarmTrap::APATAlarmTrap()
    : bIsExploded(false)
    , NetCullDistance(10000.f)
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
    bAlwaysRelevant = true;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
    BoxCollision->SetupAttachment(SceneRoot);

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(SceneRoot);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    
    Particle = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("Particle"));
    Particle->SetupAttachment(GetRootComponent());
    Particle->SetAutoActivate(false);

    SetNetCullDistanceSquared(NetCullDistance * NetCullDistance);
}

void APATAlarmTrap::InitializeTrap(APATPlayerCharacter* Installer)
{
    // 서버에서 호출 - 모든 클라이언트에 가시성 설정 요청
    if (HasAuthority())
    {
        // 기본적으로 숨김
        SetActorHiddenInGame(true);
        
        // 모든 클라이언트에게 역할에 따른 가시성 설정하도록 알림
        MulticastRPCSetVisibilityByRole();
    }
}

void APATAlarmTrap::BeginPlay()
{
    Super::BeginPlay();

    if (OnActorBeginOverlap.IsAlreadyBound(this, &ThisClass::OnLandMineBeginOverlap) == false)
    {
        OnActorBeginOverlap.AddDynamic(this, &ThisClass::OnLandMineBeginOverlap);
    }

    // 기본적으로 숨김 처리
    SetActorHiddenInGame(true);
    
    // 로컬 플레이어 역할에 따라 가시성 설정
    SetVisibilityBasedOnLocalRole();
}

void APATAlarmTrap::SetVisibilityBasedOnLocalRole()
{
    // 이미 발동된 트랩은 모두에게 보임
    if (bIsExploded)
    {
        SetActorHiddenInGame(false);
        return;
    }

    // 로컬 플레이어가 경찰이면 보이게 함
    APATPlayerCharacter* LocalPC = Cast<APATPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (LocalPC && LocalPC->GetPlayerRole() == EPlayerRole::Police)
    {
        SetActorHiddenInGame(false);
    }
    else
    {
        // 도둑이면 숨김
        SetActorHiddenInGame(true);
    }
}

void APATAlarmTrap::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    Super::EndPlay(EndPlayReason);

    if (OnActorBeginOverlap.IsAlreadyBound(this, &ThisClass::OnLandMineBeginOverlap))
    {
        OnActorBeginOverlap.RemoveDynamic(this, &ThisClass::OnLandMineBeginOverlap);
    }
}

void APATAlarmTrap::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ThisClass, bIsExploded);
}

void APATAlarmTrap::OnLandMineBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
    if (!HasAuthority() || bIsExploded) return;

    APATPlayerCharacter* OverlappingChar = Cast<APATPlayerCharacter>(OtherActor);
    if (!OverlappingChar) return;

    // 경찰은 트랩 안 밟음
    if (OverlappingChar->GetPlayerRole() == EPlayerRole::Police) return;

    // 도둑이 밟음
    bIsExploded = true;

    // 서버에서 직접 이펙트 재생
    ActivateTrapEffects();

    // 10초 뒤 파괴
    FTimerHandle DestroyTimer;
    GetWorld()->GetTimerManager().SetTimer(DestroyTimer, this, &ThisClass::DestroyTrap, 10.0f, false);
}

void APATAlarmTrap::OnRep_IsExploded()
{
    if (bIsExploded)
    {
        ActivateTrapEffects();
    }
}

void APATAlarmTrap::ActivateTrapEffects()
{
    // 1. 발동 시 모두에게 보이게 설정 (도둑 포함)
    SetActorHiddenInGame(false);

    // 2. 머테리얼 변경
    if (IsValid(ExplodedMaterial))
    {
        Mesh->SetMaterial(0, ExplodedMaterial);
    }

    // 3. 파티클 재생
    if (Particle)
    {
        Particle->Activate(true);
    }

    // 4. 사운드 재생
    if (AlarmSound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), AlarmSound, GetActorLocation());
    }
}

void APATAlarmTrap::DestroyTrap()
{
    if (HasAuthority())
    {
        Destroy();
    }
}

void APATAlarmTrap::MulticastRPCSetVisibilityByRole_Implementation()
{
    SetVisibilityBasedOnLocalRole();
}

void APATAlarmTrap::MulticastRPCActivateTrap_Implementation()
{
    // OnRep 방식으로 대체됨
}

void APATAlarmTrap::ClientRPCSetVisibilityForPolice_Implementation(bool bVisible)
{
    SetActorHiddenInGame(!bVisible);
}

void APATAlarmTrap::MulticastRPCSpawnEffect_Implementation()
{
}
