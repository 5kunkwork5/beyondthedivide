// Per-player economy state for the MMORTS template.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "RTS2D/RTS2DTypes.h"
#include "RTS2DPlayerState.generated.h"

UCLASS()
class BTD2D_API ARTS2DPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ARTS2DPlayerState();

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Economy")
	int32 SupplyUsed = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Economy")
	int32 SupplyCap = 20;

	/** Named codex resource stockpiles accumulated by harvesting, production and recipes. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Economy")
  	TArray<FRTS2DResourceAmount> Stockpiles;

	/** Per-second income of each resource, recomputed every economy tick for the HUD. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Economy")
	TArray<FRTS2DResourceAmount> IncomeRates;

	/** Per-second upkeep and recipe draw of each resource, recomputed every economy tick. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Economy")
	TArray<FRTS2DResourceAmount> UpkeepRates;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Research")
	TArray<FName> CompletedResearch;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Faction")
	ERTS2DFaction Faction = ERTS2DFaction::Artifact;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Civilization")
	ERTS2DCivStage CivStage = ERTS2DCivStage::Colonial;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Civilization")
	float StageProgress = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Civilization")
	float BoardControlPercent = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Civilization")
	FText StageObjectiveLabel;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Civilization")
	int32 BodiesControlled = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Civilization")
	int32 BodiesTotal = 6;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Civilization")
	int32 SystemsControlled = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Civilization")
	int32 SystemsTotal = 24;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Civilization")
	bool bIntergalacticPresence = false;

	/** Unreal units around each owned actor that count as controlled board cells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Civilization")
	float ControlInfluenceRadius = 800.f;

	/** True when the stockpiles hold every positive entry of Cost. */
	UFUNCTION(BlueprintPure, Category = "Economy")
	bool CanAfford(const TArray<FRTS2DResourceAmount>& Cost) const;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool SpendResources(const TArray<FRTS2DResourceAmount>& Cost);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	void RefundResources(const TArray<FRTS2DResourceAmount>& Cost);

	UFUNCTION(BlueprintPure, Category = "Economy")
	float GetIncomeRate(FName Resource) const;

	UFUNCTION(BlueprintPure, Category = "Economy")
	float GetUpkeepRate(FName Resource) const;

	UFUNCTION(BlueprintPure, Category = "Economy")
	int32 GetSupplyUsed() const { return SupplyUsed; }

	UFUNCTION(BlueprintPure, Category = "Economy")
	int32 GetSupplyCap() const { return SupplyCap; }

	UFUNCTION(BlueprintPure, Category = "Economy")
	float GetStockpile(FName Resource) const;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	void AddResource(FName Resource, float Amount);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool ConsumeResource(FName Resource, float Amount);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	void SetStockpile(FName Resource, float Amount);

  	const TArray<FRTS2DResourceAmount>& GetStockpiles() const { return Stockpiles; }

	UFUNCTION(BlueprintPure, Category = "Research")
	bool IsResearchCompleted(FName ResearchId) const;

	UFUNCTION(BlueprintCallable, Category = "Research")
	void CompleteResearch(FName ResearchId);

	const TArray<FName>& GetCompletedResearch() const { return CompletedResearch; }

	static bool LookupResearch(FName ResearchId, FRTS2DResearchDef& OutDef);
	bool CanHostResearch(FName BuildingId, FName ResearchId) const;

	UFUNCTION(BlueprintCallable, Category = "Research")
	void GetAvailableResearch(FName BuildingId, TArray<FName>& OutResearchIds) const;

	UFUNCTION(BlueprintPure, Category = "Research")
	FText GetResearchLockReason(FName ResearchId, FName HostBuildingId) const;

	UFUNCTION(BlueprintCallable, Category = "Faction")
	void SetFaction(ERTS2DFaction NewFaction);

	UFUNCTION(BlueprintPure, Category = "Faction")
	ERTS2DFaction GetFaction() const { return Faction; }

	UFUNCTION(BlueprintPure, Category = "Faction")
	FText GetFactionDisplayName() const;

	UFUNCTION(BlueprintPure, Category = "Civilization")
	ERTS2DCivStage GetCivStage() const { return CivStage; }

	UFUNCTION(BlueprintPure, Category = "Civilization")
	FText GetCivStageDisplayName() const;

	UFUNCTION(BlueprintPure, Category = "Civilization")
	FText GetStageObjectiveLabel() const { return StageObjectiveLabel; }

	UFUNCTION(BlueprintPure, Category = "Civilization")
	float GetStageProgress() const { return StageProgress; }

	UFUNCTION(BlueprintPure, Category = "Civilization")
	float GetBoardControlPercent() const { return BoardControlPercent; }

	UFUNCTION(BlueprintCallable, Category = "Civilization")
	void RegisterBodyConquered(int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Civilization")
	void RegisterSystemConquered(int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Civilization")
	void RegisterGalaxyConquered(int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Civilization")
	void SetIntergalacticPresence(bool bPresent);

	/** Synthetic board control for template testing; a negative value returns to measuring the board. */
	UFUNCTION(BlueprintCallable, Category = "Civilization")
	void SetBoardControlOverride(float Percent);

	UFUNCTION(BlueprintCallable, Category = "Civilization")
	void RecomputeCivilizationStage();

	static bool LookupFactionDef(ERTS2DFaction InFaction, FRTS2DFactionDef& OutDef);
	static bool LookupStageDef(ERTS2DCivStage InStage, FRTS2DStageDef& OutDef);
	static bool LookupFactionUnit(ERTS2DFaction InFaction, FName UnitId, FRTS2DFactionUnitDef& OutDef);
	static bool LookupBuilding(ERTS2DFaction InFaction, FName BuildingId, FRTS2DBuildingDef& OutDef);
	static bool LookupResourceDef(FName Resource, FRTS2DResourceDef& OutDef);
	static bool LookupRecipe(FName RecipeId, FRTS2DRecipeDef& OutDef);
	/** Human-readable codex name for a resource id (falls back to the id itself). */
	static FText GetResourceDisplayName(FName Resource);
	/** Codex resource icon texture loaded on demand by id convention, or null when none exists. */
	static class UTexture2D* GetResourceIcon(FName Resource);
	static FText FormatCost(const TArray<FRTS2DResourceAmount>& Cost);
	static float SumCost(const TArray<FRTS2DResourceAmount>& Cost);
	/** Lowest-tier roster row of the faction that fills a legacy role slot, or None. */
	static FName GetDefaultUnitForRole(ERTS2DFaction InFaction, FName RoleRow);
	static FName GetDefaultBuildingForRole(ERTS2DFaction InFaction, FName RoleRow);
	static FText GetRoleLabel(const FRTS2DFactionDef& FactionDef, FName DefRow);
	static ERTS2DFaction GetRivalFaction(ERTS2DFaction InFaction);
	static FName GetFactionRowName(ERTS2DFaction InFaction);
	static FName GetStageRowName(ERTS2DCivStage InStage);

	/** True when a building of this player's faction with that row stands in the world. */
	UFUNCTION(BlueprintPure, Category = "Roster")
	bool HasBuilding(FName BuildingId) const;

	/** Prerequisites standing, civ stage reached, and a row of this player's faction. */
	UFUNCTION(BlueprintPure, Category = "Roster")
	bool IsBuildingUnlocked(FName BuildingId) const;

	/** RequiredBuildings standing and civ stage reached. */
	UFUNCTION(BlueprintPure, Category = "Roster")
	bool IsUnitUnlocked(FName UnitId) const;

	/** Why a building cannot be placed ("Requires Assembly", "Requires Solar stage"), or empty. */
	UFUNCTION(BlueprintPure, Category = "Roster")
	FText GetBuildingLockReason(FName BuildingId) const;

	/** Why a unit cannot be trained, or empty when it can. */
	UFUNCTION(BlueprintPure, Category = "Roster")
	FText GetUnitLockReason(FName UnitId) const;

	UFUNCTION(BlueprintCallable, Category = "Roster")
	void GetBuildableBuildings(TArray<FName>& OutBuildingIds) const;

	/** Every building row of this player's faction, cheapest first. */
	UFUNCTION(BlueprintCallable, Category = "Roster")
	void GetFactionBuildings(TArray<FName>& OutBuildingIds) const;

	UFUNCTION(BlueprintCallable, Category = "Roster")
	void GetTrainableUnits(FName BuildingId, TArray<FName>& OutUnitIds) const;

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SeedStartingStockpiles();

	/** Debug value read by the stage engine; negative means "measure the board". */
	float ControlOverride = -1.f;
	bool bStockpilesSeeded = false;
};
