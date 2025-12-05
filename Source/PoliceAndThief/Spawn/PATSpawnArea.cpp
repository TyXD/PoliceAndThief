// Fill out your copyright notice in the Description page of Project Settings.


#include "Spawn/PATSpawnArea.h"
#include "Components/BoxComponent.h"
APATSpawnArea::APATSpawnArea()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
}

FVector APATSpawnArea::GetRandomPointInArea() const
{
	const FVector Origin = Box->GetComponentLocation();
	const FVector Extent = Box->GetScaledBoxExtent();

	const FVector Rand = FVector(
		FMath::FRandRange(-Extent.X, Extent.X),
		FMath::FRandRange(-Extent.Y, Extent.Y),
		0.f
	);
	return Origin + Rand;
}
