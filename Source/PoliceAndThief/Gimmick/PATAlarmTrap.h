// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PATAlarmTrap.generated.h"

class USceneComponent;
class UBoxComponent;
class UStaticMeshComponent;
class UParticleSystemComponent;
class UMaterial;

class APATPlayerCharacter;
class USoundBase;
class UAudioComponent;
UCLASS()
class POLICEANDTHIEF_API APATAlarmTrap : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	APATAlarmTrap();

	void SetVisibilityBasedOnLocalRole();
	
	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	void InitializeTrap(APATPlayerCharacter* Installer);

private:
	UFUNCTION()
	void OnLandMineBeginOverlap(AActor* OverlappedActor, AActor* OtherActor);
	
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastRPCSpawnEffect();
	
	UFUNCTION()
	void OnRep_IsExploded();
	void ActivateTrapEffects();

protected:
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> AlarmSound;
    
	// 도둑에게 안 보이게 처리하는 함수
	UFUNCTION(Client, Reliable)
	void ClientRPCSetVisibilityForPolice(bool bVisible);

	// 발동 시 모두에게 보여주고 색 바꾸는 함수
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCActivateTrap();
    
	// 5초 뒤 파괴용 함수
	void DestroyTrap();
	
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCSetVisibilityByRole();

private:
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Meta = (AllowPrivateAccess))
	TObjectPtr<USceneComponent> SceneRoot;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Meta = (AllowPrivateAccess))
	TObjectPtr<UBoxComponent> BoxCollision;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Meta = (AllowPrivateAccess))
	TObjectPtr<UStaticMeshComponent> Mesh;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Meta = (AllowPrivateAccess))
	TObjectPtr<UParticleSystemComponent> Particle;
	
	UPROPERTY(ReplicatedUsing = OnRep_IsExploded)
	uint8 bIsExploded : 1;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Meta = (AllowPrivateAccess))
	float NetCullDistance;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Meta = (AllowPrivateAccess))
	TObjectPtr<UMaterial> ExplodedMaterial;
};
