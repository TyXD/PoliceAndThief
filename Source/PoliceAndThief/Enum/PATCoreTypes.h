// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "PATCoreTypes.generated.h"

/**
 * 
 */
UENUM(BlueprintType)
enum class EPlayerRole : uint8
{
	None,
	Police,
	Thief,
	Citizen
};

UENUM(BlueprintType)
enum class EItemType : uint8
{
    None,
    SpeedBoost, // 도둑용 이속 증가
    PoliceLife  // 경찰용 목숨 추가
};
UCLASS()
class POLICEANDTHIEF_API UPATCoreTypes : public UObject
{
	GENERATED_BODY()
	
};
