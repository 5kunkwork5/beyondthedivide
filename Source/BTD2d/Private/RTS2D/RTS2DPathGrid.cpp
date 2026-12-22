#include "RTS2D/RTS2DPathGrid.h"

#include "Algo/Reverse.h"
#include "EngineUtils.h"
#include "RTS2D/RTS2DBoard.h"
#include "RTS2D/RTS2DLog.h"

void URTS2DPathGrid::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	for (TActorIterator<ARTS2DBoard> It(&InWorld); It; ++It)
	{
		RebuildFromBoard(*It);
		return;
	}

	UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: no ARTS2DBoard in the level, path grid stays empty"));
}

void URTS2DPathGrid::RebuildFromBoard(ARTS2DBoard* Board)
{
	if (!Board)
	{
		return;
	}

	BoardActor = Board;
	Width = FMath::Max(1, Board->GridWidth);
	Height = FMath::Max(1, Board->GridHeight);
	CellSize = FMath::Max(1.f, Board->CellSize);
	Origin = Board->GetActorLocation() - FVector(Board->GetHalfExtentXY().X, Board->GetHalfExtentXY().Y, 0.f);

	Blocked.Init(0, Width * Height);
	for (const FIntPoint& Cell : Board->ObstacleCells)
	{
		if (Board->IsInside(Cell))
		{
			Blocked[IndexOf(Cell)] = 1;
		}
	}

	bReady = true;
}

bool URTS2DPathGrid::IsWalkableIndex(int32 Index) const
{
	return Blocked.IsValidIndex(Index) && Blocked[Index] == 0;
}

bool URTS2DPathGrid::IsWalkable(const FIntPoint& Cell) const
{
	if (!bReady || Cell.X < 0 || Cell.Y < 0 || Cell.X >= Width || Cell.Y >= Height)
	{
		return false;
	}
	return IsWalkableIndex(IndexOf(Cell));
}

FIntPoint URTS2DPathGrid::WorldToCell(const FVector& World) const
{
	return FIntPoint(
		FMath::FloorToInt((World.X - Origin.X) / CellSize),
		FMath::FloorToInt((World.Y - Origin.Y) / CellSize));
}

FVector URTS2DPathGrid::CellToWorld(const FIntPoint& Cell) const
{
	return FVector(
		Origin.X + (Cell.X + 0.5f) * CellSize,
		Origin.Y + (Cell.Y + 0.5f) * CellSize,
		0.f);
}

	void URTS2DPathGrid::SetBlockedArea(const FVector& Center, float HalfExtentXY, bool bBlocked)
	{
		if (!bReady)
		{
			return;
		}

		const float Half = FMath::Max(1.f, HalfExtentXY);
		const FIntPoint Min = WorldToCell(FVector(Center.X - Half, Center.Y - Half, 0.f));
		const FIntPoint Max = WorldToCell(FVector(Center.X + Half - 1.f, Center.Y + Half - 1.f, 0.f));
		for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
		{
			for (int32 X = Min.X; X <= Max.X; ++X)
			{
				if (X < 0 || Y < 0 || X >= Width || Y >= Height)
				{
					continue;
				}
				Blocked[IndexOf(FIntPoint(X, Y))] = bBlocked ? 1 : 0;
			}
		}
	}

int32 URTS2DPathGrid::NearestWalkableIndex(int32 StartIndex) const
{
	if (IsWalkableIndex(StartIndex))
	{
		return StartIndex;
	}

	TArray<int32> Queue;
	TArray<uint8> Visited;
	Visited.Init(0, Width * Height);
	Queue.Add(StartIndex);
	Visited[StartIndex] = 1;

	const FIntPoint Dirs[4] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) };
	for (int32 Head = 0; Head < Queue.Num(); ++Head)
	{
		const FIntPoint Cell = CellOf(Queue[Head]);
		for (const FIntPoint& Dir : Dirs)
		{
			const FIntPoint Next = Cell + Dir;
			if (Next.X < 0 || Next.Y < 0 || Next.X >= Width || Next.Y >= Height)
			{
				continue;
			}
			const int32 NextIndex = IndexOf(Next);
			if (Visited[NextIndex])
			{
				continue;
			}
			if (IsWalkableIndex(NextIndex))
			{
				return NextIndex;
			}
			Visited[NextIndex] = 1;
			Queue.Add(NextIndex);
		}
	}
	return INDEX_NONE;
}

bool URTS2DPathGrid::HasLineOfSight(const FIntPoint& A, const FIntPoint& B) const
{
	int32 X0 = A.X, Y0 = A.Y;
	const int32 X1 = B.X, Y1 = B.Y;
	const int32 DX = FMath::Abs(X1 - X0);
	const int32 DY = -FMath::Abs(Y1 - Y0);
	const int32 SX = X0 < X1 ? 1 : -1;
	const int32 SY = Y0 < Y1 ? 1 : -1;
	int32 Error = DX + DY;

	while (true)
	{
		if (!IsWalkable(FIntPoint(X0, Y0)))
		{
			return false;
		}
		if (X0 == X1 && Y0 == Y1)
		{
			return true;
		}
		const int32 E2 = 2 * Error;
		if (E2 >= DY)
		{
			Error += DY;
			X0 += SX;
		}
		if (E2 <= DX)
		{
			Error += DX;
			Y0 += SY;
		}
	}
}

bool URTS2DPathGrid::FindPath(const FVector& Start, const FVector& End, TArray<FVector>& OutWorldPath) const
{
	OutWorldPath.Reset();
	if (!bReady)
	{
		return false;
	}

	FIntPoint StartCell = WorldToCell(Start);
	FIntPoint EndCell = WorldToCell(End);
	StartCell.X = FMath::Clamp(StartCell.X, 0, Width - 1);
	StartCell.Y = FMath::Clamp(StartCell.Y, 0, Height - 1);
	EndCell.X = FMath::Clamp(EndCell.X, 0, Width - 1);
	EndCell.Y = FMath::Clamp(EndCell.Y, 0, Height - 1);

	const int32 StartIndex = NearestWalkableIndex(IndexOf(StartCell));
	const int32 GoalIndex = NearestWalkableIndex(IndexOf(EndCell));
	if (StartIndex == INDEX_NONE || GoalIndex == INDEX_NONE)
	{
		return false;
	}

	if (StartIndex == GoalIndex)
	{
		OutWorldPath.Add(FVector(End.X, End.Y, 0.f));
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: path 1 cells (same cell)"));
		return true;
	}

	const int32 Count = Width * Height;
	const float Infinity = TNumericLimits<float>::Max();

	TArray<float> GScore;
	TArray<float> FScore;
	TArray<int32> CameFrom;
	GScore.Init(Infinity, Count);
	FScore.Init(Infinity, Count);
	CameFrom.Init(INDEX_NONE, Count);

	const FIntPoint Goal = CellOf(GoalIndex);
	auto Heuristic = [&Goal](const FIntPoint& Cell)
	{
		const float DX = FMath::Abs(Cell.X - Goal.X);
		const float DY = FMath::Abs(Cell.Y - Goal.Y);
		return (DX + DY) + (1.4142f - 2.f) * FMath::Min(DX, DY);
	};

	TArray<int32> Open;
	Open.Heapify([](int32 A, int32 B) { return A < B; });

	TArray<uint8> Closed;
	Closed.Init(0, Count);

	GScore[StartIndex] = 0.f;
	FScore[StartIndex] = Heuristic(CellOf(StartIndex));
	Open.HeapPush(StartIndex, [&FScore](int32 A, int32 B) { return FScore[A] < FScore[B]; });

	const FIntPoint Dirs[8] = {
		FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1),
		FIntPoint(1, 1), FIntPoint(1, -1), FIntPoint(-1, 1), FIntPoint(-1, -1)
	};

	bool bFound = false;
	while (Open.Num() > 0)
	{
		int32 Current = INDEX_NONE;
		Open.HeapPop(Current, [&FScore](int32 A, int32 B) { return FScore[A] < FScore[B]; });

		if (Current == GoalIndex)
		{
			bFound = true;
			break;
		}
		if (Closed[Current])
		{
			continue;
		}
		Closed[Current] = 1;

		const FIntPoint CurrentCell = CellOf(Current);
		for (const FIntPoint& Dir : Dirs)
		{
			const FIntPoint Next = CurrentCell + Dir;
			if (Next.X < 0 || Next.Y < 0 || Next.X >= Width || Next.Y >= Height)
			{
				continue;
			}
			const int32 NextIndex = IndexOf(Next);
			if (Closed[NextIndex] || !IsWalkableIndex(NextIndex))
			{
				continue;
			}

			const bool bDiagonal = Dir.X != 0 && Dir.Y != 0;
			if (bDiagonal && (!IsWalkable(FIntPoint(CurrentCell.X + Dir.X, CurrentCell.Y)) ||
				!IsWalkable(FIntPoint(CurrentCell.X, CurrentCell.Y + Dir.Y))))
			{
				continue;
			}

			const float StepCost = bDiagonal ? 1.4142f : 1.f;
			const float Tentative = GScore[Current] + StepCost;
			if (Tentative < GScore[NextIndex])
			{
				CameFrom[NextIndex] = Current;
				GScore[NextIndex] = Tentative;
				FScore[NextIndex] = Tentative + Heuristic(Next);
				Open.HeapPush(NextIndex, [&FScore](int32 A, int32 B) { return FScore[A] < FScore[B]; });
			}
		}
	}

	if (!bFound)
	{
		UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: path failed from (%.0f,%.0f) to (%.0f,%.0f)"),
			Start.X, Start.Y, End.X, End.Y);
		return false;
	}

	TArray<FIntPoint> Cells;
	for (int32 Index = GoalIndex; Index != INDEX_NONE; Index = CameFrom[Index])
	{
		Cells.Add(CellOf(Index));
		if (Index == StartIndex)
		{
			break;
		}
	}
	Algo::Reverse(Cells);

	// Line-of-sight smoothing: keep only corners that cannot be skipped.
	TArray<FIntPoint> Smoothed;
	if (Cells.Num() > 0)
	{
		Smoothed.Add(Cells[0]);
		int32 Anchor = 0;
		for (int32 Index = 2; Index < Cells.Num(); ++Index)
		{
			if (!HasLineOfSight(Cells[Anchor], Cells[Index]))
			{
				Smoothed.Add(Cells[Index - 1]);
				Anchor = Index - 1;
			}
		}
		Smoothed.Add(Cells.Last());
	}

	for (int32 Index = 1; Index < Smoothed.Num(); ++Index)
	{
		OutWorldPath.Add(CellToWorld(Smoothed[Index]));
	}
	if (OutWorldPath.Num() == 0)
	{
		OutWorldPath.Add(CellToWorld(Goal));
	}

	// Finish on the exact requested point so orders land where the player clicked.
	if (IsWalkable(WorldToCell(End)))
	{
		OutWorldPath.Last() = FVector(End.X, End.Y, 0.f);
	}

	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: path %d cells"), OutWorldPath.Num());
	return true;
}

FVector URTS2DPathGrid::ClampToWalkable(const FVector& World) const
{
	if (!bReady)
	{
		return World;
	}

	FIntPoint Cell = WorldToCell(World);
	Cell.X = FMath::Clamp(Cell.X, 0, Width - 1);
	Cell.Y = FMath::Clamp(Cell.Y, 0, Height - 1);
	const int32 Index = NearestWalkableIndex(IndexOf(Cell));
	return Index == INDEX_NONE ? World : CellToWorld(CellOf(Index));
}
