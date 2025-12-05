// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PATSpawnArea.generated.h"
UENUM(BlueprintType)
enum class ESpawnAreaType : uint8
{
	Police,
	Thief,
	Citizen
};
class UBoxComponent;
UCLASS()
class POLICEANDTHIEF_API APATSpawnArea : public AActor
{
	GENERATED_BODY()
public:
	APATSpawnArea();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn")
	ESpawnAreaType AreaType = ESpawnAreaType::Citizen;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UBoxComponent> Box;

	// 박스 안에서 랜덤 위치 뽑기
	FVector GetRandomPointInArea() const;

};
