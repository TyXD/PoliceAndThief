// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "PATAIController.generated.h"

/**
 * 
 */
UCLASS()
class POLICEANDTHIEF_API APATAIController : public AAIController
{
	GENERATED_BODY()
public:
	APATAIController();

protected:
	// 빙의(Possess)되었을 때 실행될 로직
	virtual void OnPossess(APawn* InPawn) override;
};
