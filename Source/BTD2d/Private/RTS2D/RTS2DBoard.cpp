#include "RTS2D/RTS2DBoard.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "RTS2D/RTS2DBuilding.h"
#include "RTS2D/RTS2DLog.h"
#include "RTS2D/RTS2DUnit.h"
#include "RTS2D/RTS2DVisuals.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/ConstructorHelpers.h"

ARTS2DBoard::ARTS2DBoard()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);

	Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ground"));
	Ground->SetupAttachment(Root);
	Ground->SetMobility(EComponentMobility::Movable);
	Ground->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Ground->SetCollisionObjectType(ECC_WorldStatic);
	Ground->SetCollisionResponseToAllChannels(ECR_Ignore);
	Ground->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Ground->SetGenerateOverlapEvents(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneMesh.Succeeded())
	{
		Ground->SetStaticMesh(PlaneMesh.Object);
	}
}

void ARTS2DBoard::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyGround();
}

void ARTS2DBoard::BeginPlay()
{
	Super::BeginPlay();
	ApplyGround();
	BuildObstacleVisuals();
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: board %dx%d cells of %.0f uu, %d obstacles"),
		GridWidth, GridHeight, CellSize, ObstacleCells.Num());
}

void ARTS2DBoard::ApplyGround()
{
	if (!Ground)
	{
		return;
	}

	// The engine Plane is 100x100 uu at scale 1.
	Ground->SetRelativeScale3D(FVector(
		FMath::Max(1, GridWidth) * CellSize / 100.f,
		FMath::Max(1, GridHeight) * CellSize / 100.f,
		1.f));

	UMaterialInterface* Material = GroundMaterial.LoadSynchronous();
	if (!Material)
	{
		Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RTS2D/Art/M_RTS2DGround.M_RTS2DGround"));
	}
	if (Material)
	{
		Ground->SetMaterial(0, Material);
	}
}

void ARTS2DBoard::BuildObstacleVisuals()
{
	if (ObstacleCells.Num() == 0)
	{
		return;
	}

	for (const FIntPoint& Cell : ObstacleCells)
	{
		UStaticMeshComponent* Visual = NewObject<UStaticMeshComponent>(this);
		Visual->SetupAttachment(Root);
		Visual->SetMobility(EComponentMobility::Movable);
		Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Visual->SetGenerateOverlapEvents(false);
		Visual->SetCastShadow(false);
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		if (Plane)
		{
			Visual->SetStaticMesh(Plane);
		}
		Visual->SetRelativeLocation(FVector(CellToWorld(Cell).X, CellToWorld(Cell).Y, 4.f));
		Visual->RegisterComponent();
		RTS2DVisuals::ApplySprite(Visual, ObstacleTexture, this, CellSize);
		ObstacleVisuals.Add(Visual);
	}
}

FVector ARTS2DBoard::CellToWorld(const FIntPoint& Cell) const
{
	const FVector2D Half = GetHalfExtentXY();
	return FVector(
		-Half.X + (Cell.X + 0.5f) * CellSize,
		-Half.Y + (Cell.Y + 0.5f) * CellSize,
		0.f);
}

FIntPoint ARTS2DBoard::WorldToCell(const FVector& World) const
{
	const FVector2D Half = GetHalfExtentXY();
	return FIntPoint(
		FMath::FloorToInt((World.X + Half.X) / CellSize),
		FMath::FloorToInt((World.Y + Half.Y) / CellSize));
}

bool ARTS2DBoard::IsInside(const FIntPoint& Cell) const
{
	return Cell.X >= 0 && Cell.Y >= 0 && Cell.X < GridWidth && Cell.Y < GridHeight;
}

bool ARTS2DBoard::IsObstacle(const FIntPoint& Cell) const
{
	return ObstacleCells.Contains(Cell);
}

	bool ARTS2DBoard::IsAreaBuildable(const FVector& Center, float HalfExtentXY) const
	{
		const float Half = FMath::Max(1.f, HalfExtentXY);
		const FIntPoint Min = WorldToCell(FVector(Center.X - Half, Center.Y - Half, 0.f));
		const FIntPoint Max = WorldToCell(FVector(Center.X + Half - 1.f, Center.Y + Half - 1.f, 0.f));
		for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
		{
			for (int32 X = Min.X; X <= Max.X; ++X)
			{
				const FIntPoint Cell(X, Y);
				if (!IsInside(Cell) || IsObstacle(Cell))
				{
					return false;
				}
			}
		}
		return true;
	}

float ARTS2DBoard::ComputeTeamControlPercent(ERTS2DTeam Team, float InfluenceRadius, int32& OutOwnedCells, int32& OutTotalCells) const
{
	OutOwnedCells = 0;
	OutTotalCells = 0;

	TArray<FVector> TeamLocations;
	for (TActorIterator<ARTS2DUnit> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It) && It->GetTeam() == Team && It->IsAlive())
		{
			TeamLocations.Add(It->GetActorLocation());
		}
	}
	for (TActorIterator<ARTS2DBuilding> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It) && It->Team == Team && It->Health > 0.f)
		{
			TeamLocations.Add(It->GetActorLocation());
		}
	}

	const float RadiusSq = FMath::Square(FMath::Max(InfluenceRadius, 0.f));
	for (int32 CellY = 0; CellY < GridHeight; ++CellY)
	{
		for (int32 CellX = 0; CellX < GridWidth; ++CellX)
		{
			const FIntPoint Cell(CellX, CellY);
			if (IsObstacle(Cell))
			{
				continue;
			}
			++OutTotalCells;

			const FVector CellWorld = CellToWorld(Cell);
			for (const FVector& Location : TeamLocations)
			{
				if (FVector::DistSquared2D(CellWorld, Location) <= RadiusSq)
				{
					++OutOwnedCells;
					break;
				}
			}
		}
	}

	return OutTotalCells > 0 ? static_cast<float>(OutOwnedCells) / static_cast<float>(OutTotalCells) : 0.f;
}

FVector2D ARTS2DBoard::GetHalfExtentXY() const
{
	return FVector2D(GridWidth * CellSize * 0.5f, GridHeight * CellSize * 0.5f);
}
