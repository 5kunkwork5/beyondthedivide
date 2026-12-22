// Shared data types for the 2D MMORTS template.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "RTS2DTypes.generated.h"

class UTexture2D;

/** A named quantity of one resource, used for costs, upkeep, recipes and stockpiles. */
USTRUCT(BlueprintType)
struct FRTS2DResourceAmount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource") FName Resource;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource") float Amount = 0.f;
};

/** Broad family of a codex resource. */
UENUM(BlueprintType)
enum class ERTS2DResourceCategory : uint8
{
	RawFlora			UMETA(DisplayName = "Raw - Flora"),
	RawFauna			UMETA(DisplayName = "Raw - Fauna"),
	RawInorganic		UMETA(DisplayName = "Raw - Inorganic"),
	RawOrganic			UMETA(DisplayName = "Raw - Organic"),
	RawMetalsMinerals	UMETA(DisplayName = "Raw - Metals and Minerals"),
	DerivedBiological	UMETA(DisplayName = "Derived - Biological"),
	DerivedInorganic	UMETA(DisplayName = "Derived - Inorganic"),
	Exotic				UMETA(DisplayName = "Exotic"),
	EnergyFlow			UMETA(DisplayName = "Energy Flow"),
	NucleicAcid			UMETA(DisplayName = "Nucleic Acid")
};

/** Which forms of a codex resource are usable. */
UENUM(BlueprintType)
enum class ERTS2DResourceState : uint8
{
	Raw			UMETA(DisplayName = "Raw only"),
	Processed	UMETA(DisplayName = "Processed only"),
	Both		UMETA(DisplayName = "Raw or processed"),
	Flow		UMETA(DisplayName = "Flow only")
};

/** One row of DT_RTS2DResources: a registered resource of the Beyond the Divide codex. */
USTRUCT(BlueprintType)
struct FRTS2DResourceDef : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource") ERTS2DResourceCategory Category = ERTS2DResourceCategory::DerivedBiological;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource") ERTS2DResourceState State = ERTS2DResourceState::Raw;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roles") bool bConstruction = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roles") bool bUpkeepFlow = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roles") bool bResearch = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roles") bool bBreeding = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roles") bool bSustenance = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roles") bool bTrade = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chain") FString Source;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chain") FString Fate;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chain") FString ChainPosition;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy") float StartingAmount = 0.f;
};

/** One row of DT_RTS2DRecipes: a per-second input to output conversion run by a building. */
USTRUCT(BlueprintType)
struct FRTS2DRecipeDef : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe") FString Description;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe") TArray<FRTS2DResourceAmount> Inputs;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe") TArray<FRTS2DResourceAmount> Outputs;
};

UENUM(BlueprintType)
enum class ERTS2DTeam : uint8
{
	Player		UMETA(DisplayName = "Player"),
	Enemy		UMETA(DisplayName = "Enemy"),
	Neutral		UMETA(DisplayName = "Neutral")
};

UENUM(BlueprintType)
enum class ERTS2DOrder : uint8
{
	None,
	Move,
	Attack,
	Harvest,
	AttackMove
};

/** One row of DT_RTS2DUnits: everything that differs between a worker, a soldier and a building. */
USTRUCT(BlueprintType)
struct FRTS2DUnitDef : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") float MaxHealth = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") float Speed = 350.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") float Damage = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") float AttackRange = 160.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") float AttackInterval = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") TArray<FRTS2DResourceAmount> Cost;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") int32 SupplyCost = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") float BuildSeconds = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") int32 HarvestAmount = 10;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") float HarvestSeconds = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Def") bool bIsWorker = false;
};

/** One entry of the command card: a fixed grid slot, its hotkey and whether it can run now. */
USTRUCT(BlueprintType)
struct FRTS2DCommand
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Command") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Command") FText Label;
	UPROPERTY(BlueprintReadOnly, Category = "Command") FText HotkeyText;
	UPROPERTY(BlueprintReadOnly, Category = "Command") int32 SlotIndex = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly, Category = "Command") bool bEnabled = true;
	UPROPERTY(BlueprintReadOnly, Category = "Command") FText DisabledReason;
	UPROPERTY(BlueprintReadOnly, Category = "Command") TArray<FRTS2DResourceAmount> Costs;
	UPROPERTY(BlueprintReadOnly, Category = "Command") TObjectPtr<UTexture2D> Icon = nullptr;
};

/** The four civilizations of the Beyond the Divide setting. */
UENUM(BlueprintType)
enum class ERTS2DFaction : uint8
{
	Artifact	UMETA(DisplayName = "The Artifact"),
	Sporocae	UMETA(DisplayName = "Sporocae"),
	Reptiloid	UMETA(DisplayName = "Reptiloid Clans"),
	Sydonian	UMETA(DisplayName = "Sydonian Conglomerate")
};

/** The five phases of civilization progression. */
UENUM(BlueprintType)
enum class ERTS2DCivStage : uint8
{
	Colonial		UMETA(DisplayName = "Colonial"),
	Planetary		UMETA(DisplayName = "Planetary"),
	Solar			UMETA(DisplayName = "Solar"),
	Galactic		UMETA(DisplayName = "Galactic"),
	Intergalactic	UMETA(DisplayName = "Intergalactic")
};

	/** The castes every faction's roster is organised into. */
	UENUM(BlueprintType)
	enum class ERTS2DUnitCaste : uint8
	{
		Worker		UMETA(DisplayName = "Worker Caste"),
		Support		UMETA(DisplayName = "Support Caste"),
		Warrior		UMETA(DisplayName = "Warrior Caste"),
		Elite		UMETA(DisplayName = "Elite Caste"),
		LightArmor	UMETA(DisplayName = "Light Armor"),
		HeavyArmor	UMETA(DisplayName = "Heavy Armor"),
		Aerial		UMETA(DisplayName = "Aerial Caste"),
		Naval		UMETA(DisplayName = "Naval Caste"),
		Cosmos		UMETA(DisplayName = "Cosmos Caste"),
		Flagship	UMETA(DisplayName = "Flagship Class")
	};

	/** One row of DT_RTS2DFactionUnits: a single named unit in a faction's caste roster. */
	USTRUCT(BlueprintType)
	struct FRTS2DFactionUnitDef : public FTableRowBase
	{
		GENERATED_BODY()

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit") ERTS2DFaction Faction = ERTS2DFaction::Sydonian;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit") ERTS2DUnitCaste Caste = ERTS2DUnitCaste::Worker;
		/** Legacy role slot this unit fills: Worker, Soldier, Raider, HQ or Barracks. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit") FName RoleRow = TEXT("Worker");
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit") FText DisplayName;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit") int32 Tier = 1;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float MaxHealth = 100.f;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float Speed = 350.f;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float Damage = 10.f;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float AttackRange = 160.f;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float AttackInterval = 1.f;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") TArray<FRTS2DResourceAmount> Cost;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") int32 SupplyCost = 1;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float TrainSeconds = 5.f;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") int32 HarvestAmount = 10;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float HarvestSeconds = 3.f;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") ERTS2DCivStage RequiredStage = ERTS2DCivStage::Colonial;
		/** Buildings that must stand for this unit to be trainable at ProducedBy. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") TArray<FName> RequiredBuildings;
		/** The building row that trains this unit. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") FName ProducedBy;
		/** Research projects that must be completed before this unit may be trained. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") TArray<FName> RequiredResearch;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual") TSoftObjectPtr<UTexture2D> Sprite;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual") FLinearColor Tint = FLinearColor::White;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual") float BodySize = 190.f;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Role") bool bIsWorker = false;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Role") bool bIsSupport = false;
	};

	/** One resource entry of a building's production, harvesting or processing column.
	    Entries joined by :: in the roster form one shared-capacity group: each entry is its own
	    maximum output, and the player directs the ratio in which the group's shared capacity is split. */
	USTRUCT(BlueprintType)
	struct FRTS2DResourceRate
	{
		GENERATED_BODY()

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource") FName Resource;
		/** Maximum per second this entry can reach when the shared capacity is directed to it. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource") float MaxPerSecond = 0.f;
		/** Entries in the same column with the same non-negative id share one capacity pool (-1 = independent). */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource") int32 SharedGroup = -1;
		/** Total per second shared by this group; the player directs its ratio among the group's entries. 0 = independent. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource") float SharedCapacityPerSecond = 0.f;
		/** Original value from the roster sheet, e.g. "8 Yeast Protein" or "4L Water". */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource") FString RawValue;
	};

	UENUM(BlueprintType)
	enum class ERTS2DResearchCategory : uint8
	{
		Infrastructure	UMETA(DisplayName = "Infrastructure Research"),
		Genetics		UMETA(DisplayName = "Genetics Research"),
		Cybernetics		UMETA(DisplayName = "Cybernetic Research")
	};

	/** One named research project, hosted by eligible buildings and gating unlocks. */
	USTRUCT(BlueprintType)
	struct FRTS2DResearchDef : public FTableRowBase
	{
		GENERATED_BODY()

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Research") ERTS2DResearchCategory Category = ERTS2DResearchCategory::Infrastructure;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Research") FText DisplayName;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Research") FText Description;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Research") TArray<FRTS2DResourceAmount> Cost;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Research") float ResearchSeconds = 15.f;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") TArray<FName> RequiredResearch;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") TArray<FName> RequiredBuildings;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") TArray<FName> UnlockedBuildings;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") TArray<FName> UnlockedUnits;
	};

	/** One row of DT_RTS2DBuildings: a placeable building in a faction's production tree. */
	USTRUCT(BlueprintType)
	struct FRTS2DBuildingDef : public FTableRowBase
	{
		GENERATED_BODY()

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") ERTS2DFaction Faction = ERTS2DFaction::Sydonian;
		/** Legacy role slot this building fills: HQ, Barracks, or None for tech-only nodes. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") FName RoleRow = NAME_None;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") FText DisplayName;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") float MaxHealth = 800.f;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") TArray<FRTS2DResourceAmount> Cost;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") float BuildSeconds = 8.f;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") bool bIsDropSite = false;
		/** Footprint edge length in Unreal units. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") float FootprintUU = 400.f;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") ERTS2DCivStage RequiredStage = ERTS2DCivStage::Colonial;
		/** Buildings that must stand before this one may be placed. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") TArray<FName> Prerequisites;
		/** Units this building trains (their RequiredBuildings still gate them). */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") TArray<FName> ProducedUnits;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structure") FString Classification;
		/** Units required to operate the structure (roster unit row ids). */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structure") TArray<FName> RequiredUnits;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structure") FString Research;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structure") FString Genetics;
		/** Production entries. Entries sharing a SharedGroup pool their SharedCapacityPerSecond and the player sets the ratio. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resources") TArray<FRTS2DResourceRate> ResourcesProduced;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resources") TArray<FRTS2DResourceRate> ResourcesHarvested;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resources") TArray<FRTS2DResourceRate> ResourcesProcessed;
		/** Workers that must stand within BuildRadius for construction to advance. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") int32 RequiredBuilders = 1;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") float BuildRadius = 320.f;
		/** Per-second upkeep drawn from the owner's stockpiles; "Crystals" draws from Crystals. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy") TArray<FRTS2DResourceAmount> Upkeep;
		/** Recipes from DT_RTS2DRecipes this building runs while operational (inputs consumed, outputs produced, per second). */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy") TArray<FName> Recipes;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Work") int32 WorkCapacity = 0;
		/** Work coefficient as written in the roster, e.g. "15%/Wu". */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Work") FString WorkedCoEff;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structure") FString Notes;
		/** Named research projects that may be queued at this structure. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") TArray<FName> ResearchProjects;
		/** Research projects that must be completed before this structure may be placed. */
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unlock") TArray<FName> RequiredResearch;

		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual") TSoftObjectPtr<UTexture2D> Sprite;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual") FLinearColor Tint = FLinearColor::White;
		UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual") float BodySize = 340.f;
	};

/** What a stage measures before it hands the ladder to the next phase. */
UENUM(BlueprintType)
enum class ERTS2DStageMetric : uint8
{
	BoardControl	UMETA(DisplayName = "Board Control"),
	Bodies			UMETA(DisplayName = "Bodies Conquered"),
	Systems			UMETA(DisplayName = "Systems Conquered"),
	Galaxy			UMETA(DisplayName = "Whole Galaxy"),
	Intergalactic	UMETA(DisplayName = "Outside The Galaxy")
};

/** One row of DT_RTS2DFactions: identity plus the doctrine applied to the shared template units. */
USTRUCT(BlueprintType)
struct FRTS2DFactionDef : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Faction") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Faction") FText Tagline;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Faction") FText LanderName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Faction") FLinearColor PrimaryColor = FLinearColor(0.35f, 0.75f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labels") FText WorkerLabel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labels") FText SoldierLabel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labels") FText RaiderLabel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labels") FText HeadquarterLabel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labels") FText ProductionLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doctrine") float HealthMultiplier = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doctrine") float DamageMultiplier = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doctrine") float SpeedMultiplier = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doctrine") float HarvestMultiplier = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doctrine") float CostMultiplier = 1.f;
};

/** One row of DT_RTS2DStages: the requirement that opens the next civilization stage. */
USTRUCT(BlueprintType)
struct FRTS2DStageDef : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage") FText ObjectiveLabel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage") ERTS2DStageMetric Metric = ERTS2DStageMetric::BoardControl;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stage") float Threshold = 0.66f;
};
