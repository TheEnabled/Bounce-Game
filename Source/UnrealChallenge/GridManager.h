#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TileActor.h"
#include "GridManager.generated.h"

UCLASS()
class UNREALCHALLENGE_API AGridManager : public AActor
{
	GENERATED_BODY()

public:
	AGridManager();

	UPROPERTY(EditAnywhere, Category = "Grid")
	TSubclassOf<ATileActor> TileClass;

	UPROPERTY(EditAnywhere, Category = "Grid")
	float TileSize = 200.0f; 

	UPROPERTY(EditAnywhere, Category = "Grid")
	int32 GridSize = 4;

	UPROPERTY(EditAnywhere, Category = "Grid")
	int32 MineCount = 4;

	virtual void BeginPlay() override;

	void GenerateGrid();
	void RevealTileAt(int32 X, int32 Y);

private:
	TArray<ATileActor*> Tiles; 
	bool IsValid(int32 X, int32 Y) const;
	int32 IndexFromXY(int32 X, int32 Y) const { return X + Y * GridSize; }
	bool bIsGameOver = false;
};
