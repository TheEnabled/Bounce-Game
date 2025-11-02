#include "GridManager.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/Engine.h"

AGridManager::AGridManager() { PrimaryActorTick.bCanEverTick = false; }

void AGridManager::BeginPlay()
{
	Super::BeginPlay();
	GenerateGrid();
}

void AGridManager::GenerateGrid()
{
	if (!TileClass) { UE_LOG(LogTemp, Error, TEXT("TileClass not set on GridManager")); return; }

	Tiles.Empty();
	
	for (int y = 0; y < GridSize; ++y)
	{
		for (int x = 0; x < GridSize; ++x)
		{
			FVector Loc = GetActorLocation() + FVector(x * TileSize, y * TileSize, 0.f);
			FActorSpawnParameters P;
			ATileActor* T = GetWorld()->SpawnActor<ATileActor>(TileClass, Loc, FRotator::ZeroRotator, P);
			T->InitializeTile(x, y);
			Tiles.Add(T);
		}
	}

	
	TArray<int32> chosen;
	while (chosen.Num() < MineCount)
	{
		int32 idx = FMath::RandRange(0, Tiles.Num() - 1);
		if (!chosen.Contains(idx))
		{
			chosen.Add(idx);
			Tiles[idx]->bIsMine = true;
		}
	}

	
	for (int y = 0; y < GridSize; ++y)
		for (int x = 0; x < GridSize; ++x)
		{
			ATileActor* T = Tiles[IndexFromXY(x, y)];
			if (T->bIsMine) continue;
			int32 count = 0;
			for (int dy = -1; dy <= 1; ++dy)
				for (int dx = -1; dx <= 1; ++dx)
				{
					if (dx == 0 && dy == 0) continue;
					int nx = x + dx, ny = y + dy;
					if (IsValid(nx, ny) && Tiles[IndexFromXY(nx, ny)]->bIsMine) count++;
				}
			T->AdjacentMines = count;
		}
}

bool AGridManager::IsValid(int32 X, int32 Y) const { return X >= 0 && Y >= 0 && X < GridSize && Y < GridSize; }

void AGridManager::RevealTileAt(int32 X, int32 Y)
{
	if (bIsGameOver || !IsValid(X, Y)) return;
	ATileActor* T = Tiles[IndexFromXY(X, Y)];
	if (!T || T->bIsRevealed) return;

	T->RevealTile();

	if (T->bIsMine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("Mine hit! Game Over."));
		bIsGameOver = true;
		return;
	}

	
	int revealed = 0;
	for (ATileActor* tile : Tiles) if (tile->bIsRevealed) ++revealed;
	if (revealed == (Tiles.Num() - MineCount))
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, TEXT("You win!"));
		bIsGameOver = true;
	}
}
