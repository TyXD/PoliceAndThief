// Fill out your copyright notice in the Description page of Project Settings.


#include "Gimmick/PATBuffBox.h"

#include "Components/BoxComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Character/PATPlayerCharacter.h"
#include "GameState/PATGameStateBase.h" // 경찰 목숨 조정을 위해 추가

// Sets default values
APATBuffBox::APATBuffBox()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->SetBoxExtent(FVector(40.0f, 42.0f, 30.0f));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(TriggerBox);
	Mesh->SetRelativeLocation(FVector(0.0f, -3.5f, -30.0f));
	Mesh->SetCollisionProfileName(TEXT("NoCollision"));

	ParticleEffect = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("ParticleEffect"));
	ParticleEffect->SetupAttachment(TriggerBox);
	ParticleEffect->bAutoActivate = false;
}

void APATBuffBox::BeginPlay()
{
	Super::BeginPlay();

	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnOverlapBegin);
}

void APATBuffBox::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepHitResult)
{
	if (HasAuthority() == false)
	{
		return;
	}

	APATPlayerCharacter* OverlappingCharacter = Cast<APATPlayerCharacter>(OtherActor);
	if (IsValid(OverlappingCharacter) == false)
	{
		return;
	}

	bool bEffectApplied = false;

	switch (ItemType)
	{
	case EItemType::SpeedBoost:
		// 도둑만 이속 증가 효과를 받음
		if (OverlappingCharacter->GetPlayerRole() == EPlayerRole::Thief)
		{
			OverlappingCharacter->ApplySpeedBuff(BuffValue, 10.0f); // 10초간 지속
			bEffectApplied = true;
		}
		break;

	case EItemType::PoliceLife:
		// 경찰만 목숨 추가 효과를 받음
		if (OverlappingCharacter->GetPlayerRole() == EPlayerRole::Police)
		{
			APATGameStateBase* GS = GetWorld()->GetGameState<APATGameStateBase>();
			if (GS)
			{
				OverlappingCharacter->AddTrapCount(1);
				bEffectApplied = true;
			}
		}
		break;
            
	default:
		break;
	}

	// 효과가 적용되었을 때만 아이템을 숨기고 파괴
	if (bEffectApplied)
	{
		MulticastRPCPlayEffectAndHide();
		SetActorEnableCollision(false);
	}
}

void APATBuffBox::OnEffectFinished(UParticleSystemComponent* ParticleSystem)
{
	if (HasAuthority())
	{
		Destroy();
	}
}

void APATBuffBox::MulticastRPCPlayEffectAndHide_Implementation()
{
	// 1. 파티클 재생
	if (ParticleEffect)
	{
		ParticleEffect->Activate(true);
        
		// 파티클이 끝나면 파괴되도록 델리게이트 연결 (서버에서만 Destroy 호출하게 분기 가능)
		if (HasAuthority())
		{
			ParticleEffect->OnSystemFinished.AddDynamic(this, &ThisClass::OnEffectFinished);
		}
	}

	// 2. 메시 숨기기 (시각적으로 사라짐)
	if (Mesh)
	{
		Mesh->SetHiddenInGame(true);
	}
    
	// 3. 콜리전 끄기 (클라이언트 예측 보정용, 실제 판정은 이미 서버에서 껐음)
	SetActorEnableCollision(false);
}
