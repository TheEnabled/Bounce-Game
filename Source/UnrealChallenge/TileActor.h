#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "TileActor.generated.h"

UCLASS()
class UNREALCHALLENGE_API ATileActor : public AActor
{
	GENERATED_BODY()

public:
	ATileActor();

	UPROPERTY(VisibleAnywhere, Category = "Tile")
	UStaticMeshComponent* TileMesh;

	UPROPERTY(VisibleAnywhere, Category = "Tile")
	UTextRenderComponent* Label;

	bool bIsMine = false;
	bool bIsRevealed = false;
	int32 AdjacentMines = 0;

	int32 TileX = 0;
	int32 TileY = 0;

	void InitializeTile(int32 X, int32 Y); 
	void RevealTile();

protected:
	virtual void BeginPlay() override;
};
