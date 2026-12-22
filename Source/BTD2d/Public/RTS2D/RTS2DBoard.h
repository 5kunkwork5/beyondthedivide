// The playfield: a flat XY board at Z = 0 that owns its grid geometry and blocked cells.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RTS2D/RTS2DTypes.h"
#include "RTS2DBoard.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UTexture2D;
class UMaterialInterface;

UCLASS()
class BTD2D_API ARTS2DBoard : public AActor
{
	GENERATED_BODY()

public:
	ARTS2DBoard();

	/** Board size in cells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Board")
	int32 GridWidth = 40;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Board")
	int32 GridHeight = 40;

	/** Cell edge length in Unreal units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Board")
	float CellSize = 200.f;

	/** Cells that cannot be entered (obstacles). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Board")
	TArray<FIntPoint> ObstacleCells;

	/** Texture drawn on every obstacle cell. */
	UPROPERTY(EditAnywhere, Category = "Board")
	TObjectPtr<UTexture2D> ObstacleTexture;

	/** Material for the ground quad. */
	UPROPERTY(EditAnywhere, Category = "Board")
	TSoftObjectPtr<UMaterialInterface> GroundMaterial;

	UFUNCTION(BlueprintPure, Category = "Board")
	FVector CellToWorld(const FIntPoint& Cell) const;

	UFUNCTION(BlueprintPure, Category = "Board")
	FIntPoint WorldToCell(const FVector& World) const;

	UFUNCTION(BlueprintPure, Category = "Board")
	bool IsInside(const FIntPoint& Cell) const;

	UFUNCTION(BlueprintPure, Category = "Board")
	bool IsObstacle(const FIntPoint& Cell) const;

	/** True when every cell under the square footprint is inside the board and unobstructed. */
	UFUNCTION(BlueprintPure, Category = "Board")
	bool IsAreaBuildable(const FVector& Center, float HalfExtentXY) const;

	/** Share (0..1) of walkable cells inside InfluenceRadius of an actor of Team. */
	UFUNCTION(BlueprintPure, Category = "Board")
	float ComputeTeamControlPercent(ERTS2DTeam Team, float InfluenceRadius, int32& OutOwnedCells, int32& OutTotalCells) const;

	/** Half the board size in Unreal units. */
	UFUNCTION(BlueprintPure, Category = "Board")
	FVector2D GetHalfExtentXY() const;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Board")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Board")
	TObjectPtr<UStaticMeshComponent> Ground;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ObstacleVisuals;

	void ApplyGround();
	void BuildObstacleVisuals();
};
