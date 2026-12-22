// World subsystem holding the walkability grid and the eight-way A* used by every unit.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RTS2DPathGrid.generated.h"

class ARTS2DBoard;

UCLASS()
class BTD2D_API URTS2DPathGrid : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	/** Rebuilds walkability from a board actor. */
	void RebuildFromBoard(ARTS2DBoard* Board);

	UFUNCTION(BlueprintPure, Category = "Pathing")
	bool IsReady() const { return bReady; }

	bool IsWalkable(const FIntPoint& Cell) const;

	/** A* between two world points; the last point is the requested end point. */
	bool FindPath(const FVector& Start, const FVector& End, TArray<FVector>& OutWorldPath) const;

	/** Nearest walkable cell centre to a world point. */
	FVector ClampToWalkable(const FVector& World) const;

	/** Blocks (or clears) every cell under a square footprint, for placed buildings. */
	void SetBlockedArea(const FVector& Center, float HalfExtentXY, bool bBlocked);

	FIntPoint WorldToCell(const FVector& World) const;
	FVector CellToWorld(const FIntPoint& Cell) const;

	UFUNCTION(BlueprintPure, Category = "Pathing")
	FVector2D GetGridSize() const { return FVector2D(Width, Height); }

protected:
	UPROPERTY()
	TObjectPtr<ARTS2DBoard> BoardActor;

	TArray<uint8> Blocked;
	int32 Width = 0;
	int32 Height = 0;
	float CellSize = 200.f;
	FVector Origin = FVector::ZeroVector;
	bool bReady = false;

	int32 IndexOf(const FIntPoint& Cell) const { return Cell.Y * Width + Cell.X; }
	FIntPoint CellOf(int32 Index) const { return FIntPoint(Index % Width, Index / Width); }
	bool IsWalkableIndex(int32 Index) const;
	int32 NearestWalkableIndex(int32 StartIndex) const;
	bool HasLineOfSight(const FIntPoint& A, const FIntPoint& B) const;
};
