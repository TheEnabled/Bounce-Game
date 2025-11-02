#include "TileActor.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"

ATileActor::ATileActor()
{
	PrimaryActorTick.bCanEverTick = false;

	TileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TileMesh"));
	SetRootComponent(TileMesh);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(RootComponent);
	Label->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	Label->SetRelativeLocation(FVector(0, 0, 10)); 
	Label->SetText(FText::FromString("?"));
}

void ATileActor::BeginPlay()
{
	Super::BeginPlay();
	Label->SetText(FText::FromString("?"));
}

void ATileActor::InitializeTile(int32 X, int32 Y)
{
	TileX = X;
	TileY = Y;

	FString CoordLabel = FString::Printf(TEXT("[%d, %d]"), X, Y);
	Label->SetText(FText::FromString(CoordLabel));
}

void ATileActor::RevealTile()
{
	if (bIsRevealed)
		return;

	bIsRevealed = true;

	FString Display;
	if (bIsMine)
		Display = TEXT("X");
	else if (AdjacentMines > 0)
		Display = FString::FromInt(AdjacentMines);
	else
		Display = TEXT("_");

	Label->SetText(FText::FromString(Display));
}
