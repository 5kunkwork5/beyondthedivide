// A sprite building: a drop-off (HQ) and/or a production site (barracks).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RTS2D/RTS2DTypes.h"
#include "RTS2DBuilding.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USphereComponent;
class UTexture2D;
class UDataTable;
class ARTS2DUnit;

USTRUCT()
struct FRTS2DProductionOrder
{
	GENERATED_BODY()

	UPROPERTY()
	TSubclassOf<ARTS2DUnit> UnitClass;

	/** Roster row of the unit being built (empty for a legacy class-only order). */
	UPROPERTY()
	FName UnitId;

	UPROPERTY()
	FText Label;

	UPROPERTY()
	TArray<FRTS2DResourceAmount> Cost;

	float Remaining = 0.f;
	float Total = 0.f;
};

UCLASS()
class BTD2D_API ARTS2DBuilding : public AActor
{
	GENERATED_BODY()

public:
	ARTS2DBuilding();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building")
	FName DefRow = TEXT("Barracks");

	/** Roster row in DT_RTS2DBuildings; empty falls back to the faction's default for DefRow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building")
	FName BuildingId;

	/** A placement ghost: no collision, no production, not counted as a built structure. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	bool bIsPreview = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building")
	ERTS2DTeam Team = ERTS2DTeam::Player;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building")
	bool bIsDropOff = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building")
	TSubclassOf<ARTS2DUnit> TrainableUnitClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building")
	FVector RallyLocation = FVector(600.f, 0.f, 0.f);

	UPROPERTY(VisibleAnywhere, Category = "Building")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Building")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Translucent footprint outline shown only on a placement ghost. */
	UPROPERTY(VisibleAnywhere, Category = "Building")
	TObjectPtr<UStaticMeshComponent> FootprintOutline;

	UPROPERTY(EditAnywhere, Category = "Building")
	TObjectPtr<UTexture2D> BodyTexture;

	/** Sprite width in Unreal units. */
	UPROPERTY(EditAnywhere, Category = "Building")
	float BodySize = 340.f;

	UPROPERTY(VisibleAnywhere, Category = "Building")
	TObjectPtr<USphereComponent> PickSphere;

	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "Building")
	float Health = 500.f;

	UPROPERTY(BlueprintReadOnly, Category = "Building")
	float MaxHealth = 500.f;

	UFUNCTION(BlueprintCallable, Category = "Building")
	bool TrainUnit(FName InUnitId = NAME_None);

	UFUNCTION(BlueprintPure, Category = "Building")
	bool CanTrain() const { return !BuildingDef.ProducedUnits.IsEmpty() || TrainableUnitClass != nullptr; }

	/** The units this building trains, in roster order. */
	UFUNCTION(BlueprintPure, Category = "Building")
	const TArray<FName>& GetProducedUnits() const { return BuildingDef.ProducedUnits; }

	UFUNCTION(BlueprintPure, Category = "Building")
	FName GetBuildingId() const { return BuildingId; }

  	UFUNCTION(BlueprintPure, Category = "Building")
  	bool IsUnderConstruction() const { return bUnderConstruction; }

  	UFUNCTION(BlueprintPure, Category = "Building")
  	float GetConstructionProgress() const { return FMath::Clamp(ConstructionProgress, 0.f, 1.f); }

  	UFUNCTION(BlueprintPure, Category = "Building")
  	int32 GetActiveBuilderCount() const { return ActiveBuilders; }

  	UFUNCTION(BlueprintPure, Category = "Building")
  	int32 GetRequiredBuilderCount() const { return FMath::Max(1, BuildingDef.RequiredBuilders); }

  	UFUNCTION(BlueprintPure, Category = "Building")
  	bool IsUpkeepDelinquent() const { return bUpkeepDelinquent; }

  	/** True when a building recipe stopped because an input resource is missing. */
  	UFUNCTION(BlueprintPure, Category = "Building")
  	bool IsRecipeStarved() const { return bRecipeStarved; }

  	UFUNCTION(BlueprintPure, Category = "Building")
  	FName GetRecipeMissingInput() const { return RecipeMissingInput; }

  	UFUNCTION(BlueprintPure, Category = "Building")
  	bool IsOperational() const;

  	UFUNCTION(BlueprintPure, Category = "Building")
  	FName GetActiveResearchId() const { return ActiveResearchId; }

  	UFUNCTION(BlueprintPure, Category = "Building")
  	float GetResearchProgress() const;

  	UFUNCTION(BlueprintPure, Category = "Building")
  	int32 GetResearchQueueCount() const { return ResearchQueue.Num(); }

  	UFUNCTION(BlueprintPure, Category = "Building")
  	bool IsResearchQueued(FName ResearchId) const;

  	UFUNCTION(BlueprintCallable, Category = "Research")
  	bool StartResearch(FName ResearchId);

  	UFUNCTION(BlueprintCallable, Category = "Research")
  	bool CancelResearch();

  	const FRTS2DBuildingDef& GetBuildingDef() const { return BuildingDef; }
  	void BeginConstruction();
  	void SetUpkeepDelinquent(bool bDelinquent);
  	void ComputeProductionRates(TArray<FName>& OutResources, TArray<float>& OutRates) const;
  	void SetProductionShareFocus(int32 ColumnIndex, int32 GroupId, FName Resource);
  	void SetProductionShareEven(int32 ColumnIndex, int32 GroupId);
  	const TMap<FName, float>& GetProductionShares() const { return ProductionShares; }

	UFUNCTION(BlueprintPure, Category = "Building")
	float GetProductionProgress() const;

	UFUNCTION(BlueprintPure, Category = "Building")
	int32 GetQueueCount() const { return Queue.Num(); }

	UFUNCTION(BlueprintPure, Category = "Building")
	float GetQueueItemProgress(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Building")
	FText GetQueueItemName(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Building")
	UTexture2D* GetQueueItemIcon(int32 Index) const;

	/** World-space rally point, stored relative to the building. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	void SetRallyLocation(const FVector& WorldLocation);

	UFUNCTION(BlueprintPure, Category = "Building")
	FVector GetRallyWorldLocation() const { return GetActorLocation() + RallyLocation; }

	UFUNCTION(BlueprintCallable, Category = "Building")
	bool CancelProduction();

	UFUNCTION(BlueprintPure, Category = "Building")
	FText GetDisplayName() const { return Def.DisplayName; }

	UFUNCTION(BlueprintPure, Category = "Building")
	bool IsDropOff() const { return bIsDropOff; }

	UFUNCTION(BlueprintPure, Category = "Building")
	ERTS2DTeam GetTeam() const { return Team; }

	/** Applies the faction's doctrine and role label over the building's base def. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	void ApplyFactionDoctrine(const FRTS2DFactionDef& FactionDef);

	/** What a queued unit costs this building's owner, after the faction's cost multiplier. */
	UFUNCTION(BlueprintPure, Category = "Building")
	TArray<FRTS2DResourceAmount> GetTrainCostFor(FName InUnitId = NAME_None) const;

	/** Blocks this building's footprint cells so units path around it. */
	void BlockFootprint(const FVector& Center, float HalfExtentXY);

	/** Recolours the sprite without rebuilding its material. */
	void SetSpriteTint(const FLinearColor& Tint);

	/** Applies the white translucent placement wireframe and footprint outline, or red when blocked. */
	void ApplyPreviewVisuals(float HalfExtent, bool bValid);

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION()
	void OnRep_Health();

	FRTS2DUnitDef Def;
	FRTS2DUnitDef BaseDef;
	FRTS2DBuildingDef BuildingDef;
  	UPROPERTY(Replicated)
  	bool bUnderConstruction = false;
  	UPROPERTY(Replicated)
  	float ConstructionProgress = 0.f;
  	UPROPERTY(Replicated)
  	int32 ActiveBuilders = 0;
  	UPROPERTY(Replicated)
  	bool bUpkeepDelinquent = false;
  	UPROPERTY(Replicated)
  	bool bRecipeStarved = false;
  	UPROPERTY(Replicated)
  	FName RecipeMissingInput;
  	UPROPERTY(Replicated)
  	FName ActiveResearchId;
  	UPROPERTY(Replicated)
  	float ResearchRemaining = 0.f;
  	UPROPERTY(Replicated)
  	float ResearchTotal = 0.f;
  	TArray<FName> ResearchQueue;
  	TMap<FName, float> ProductionShares;
	ERTS2DFaction Faction = ERTS2DFaction::Artifact;
	float CostMultiplier = 1.f;
	FLinearColor SpriteTint = FLinearColor::White;
	TArray<FRTS2DProductionOrder> Queue;
	FVector BlockedCenter = FVector::ZeroVector;
	float BlockedHalfExtent = 0.f;

	FName ResolveBuildingId() const;
	void ApplyRosterVisuals();
	void EnsureFootprintBlocked();

	void ApplyDef();
	void FinishProduction();
	ERTS2DFaction ResolveFaction() const;
  	void TickConstruction(float DeltaSeconds);
  	void TickResearch(float DeltaSeconds);
  	void TickRecipes(float DeltaSeconds);
  	void StartNextResearch();
  	const TArray<FRTS2DResourceRate>* GetResourceColumn(int32 ColumnIndex) const;
};
