// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Enum/PATCoreTypes.h"
#include "PATAICharacter.generated.h"

class UStateTreeComponent;

UCLASS()
class POLICEANDTHIEF_API APATAICharacter : public ACharacter
{
	GENERATED_BODY()
public:
	APATAICharacter();

protected:
	virtual void BeginPlay() override;

public:
	// 시민도 공격받으면 죽어야 하니 TakeDamage는 필요함
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	// StateTree 컴포넌트 (AI 로직용)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStateTreeComponent> StateTreeComponent;

	// 시민 역할 (항상 Citizen)
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Role")
	EPlayerRole PlayerRole = EPlayerRole::Citizen;

};
