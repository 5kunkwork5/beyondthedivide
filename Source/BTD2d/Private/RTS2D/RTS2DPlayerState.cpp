#include "RTS2D/RTS2DPlayerState.h"

#include "EngineUtils.h"
#include "Engine/Texture2D.h"
#include "Net/UnrealNetwork.h"
#include "RTS2D/RTS2DBoard.h"
#include "RTS2D/RTS2DBuilding.h"
#include "RTS2D/RTS2DGameState.h"
#include "RTS2D/RTS2DLog.h"
#include "RTS2D/RTS2DUnit.h"

namespace
{
	UDataTable* LoadFactionTable()
	{
		static TWeakObjectPtr<UDataTable> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UDataTable>(nullptr, TEXT("/Game/RTS2D/Data/DT_RTS2DFactions.DT_RTS2DFactions"));
		}
		return Cached.Get();
	}

	UDataTable* LoadStageTable()
	{
		static TWeakObjectPtr<UDataTable> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UDataTable>(nullptr, TEXT("/Game/RTS2D/Data/DT_RTS2DStages.DT_RTS2DStages"));
		}
		return Cached.Get();
	}

	UDataTable* LoadFactionUnitTable()
	{
		static TWeakObjectPtr<UDataTable> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UDataTable>(nullptr, TEXT("/Game/RTS2D/Data/DT_RTS2DFactionUnits.DT_RTS2DFactionUnits"));
		}
		return Cached.Get();
	}

	UDataTable* LoadBuildingTable()
	{
		static TWeakObjectPtr<UDataTable> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UDataTable>(nullptr, TEXT("/Game/RTS2D/Data/DT_RTS2DBuildings.DT_RTS2DBuildings"));
		}
		return Cached.Get();
	}

	UDataTable* LoadResearchTable()
	{
		static TWeakObjectPtr<UDataTable> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UDataTable>(nullptr, TEXT("/Game/RTS2D/Data/DT_RTS2DResearch.DT_RTS2DResearch"));
		}
		return Cached.Get();
	}

	UDataTable* LoadResourceTable()
	{
		static TWeakObjectPtr<UDataTable> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UDataTable>(nullptr, TEXT("/Game/RTS2D/Data/DT_RTS2DResources.DT_RTS2DResources"));
		}
		return Cached.Get();
	}

	UDataTable* LoadRecipeTable()
	{
		static TWeakObjectPtr<UDataTable> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UDataTable>(nullptr, TEXT("/Game/RTS2D/Data/DT_RTS2DRecipes.DT_RTS2DRecipes"));
		}
		return Cached.Get();
	}

	void RTS2DAddRate(TArray<FRTS2DResourceAmount>& Rates, FName Resource, float Amount)
	{
		for (FRTS2DResourceAmount& Entry : Rates)
		{
			if (Entry.Resource == Resource)
			{
				Entry.Amount += Amount;
				return;
			}
		}
		FRTS2DResourceAmount NewEntry;
		NewEntry.Resource = Resource;
		NewEntry.Amount = Amount;
		Rates.Add(NewEntry);
	}
	bool MeetsStage(ERTS2DCivStage Current, ERTS2DCivStage Required)
	{
		return static_cast<uint8>(Current) >= static_cast<uint8>(Required);
	}
}

ARTS2DPlayerState::ARTS2DPlayerState()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f;
}

void ARTS2DPlayerState::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		SeedStartingStockpiles();
	}
}

void ARTS2DPlayerState::SeedStartingStockpiles()
{
	if (bStockpilesSeeded)
	{
		return;
	}
	bStockpilesSeeded = true;
	const UDataTable* Table = LoadResourceTable();
	int32 Count = 0;
	if (Table)
	{
		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			const FRTS2DResourceDef* Row = reinterpret_cast<const FRTS2DResourceDef*>(Pair.Value);
			if (Row && Row->StartingAmount > 0.f)
			{
				SetStockpile(Pair.Key, Row->StartingAmount);
				++Count;
			}
		}
	}
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: seeded starting stockpiles (%d resources)"), Count);
}

void ARTS2DPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARTS2DPlayerState, SupplyUsed);
	DOREPLIFETIME(ARTS2DPlayerState, SupplyCap);
  	DOREPLIFETIME(ARTS2DPlayerState, Stockpiles);
	DOREPLIFETIME(ARTS2DPlayerState, IncomeRates);
	DOREPLIFETIME(ARTS2DPlayerState, UpkeepRates);
  	DOREPLIFETIME(ARTS2DPlayerState, CompletedResearch);
	DOREPLIFETIME(ARTS2DPlayerState, Faction);
	DOREPLIFETIME(ARTS2DPlayerState, CivStage);
	DOREPLIFETIME(ARTS2DPlayerState, StageProgress);
	DOREPLIFETIME(ARTS2DPlayerState, BoardControlPercent);
	DOREPLIFETIME(ARTS2DPlayerState, StageObjectiveLabel);
	DOREPLIFETIME(ARTS2DPlayerState, BodiesControlled);
	DOREPLIFETIME(ARTS2DPlayerState, SystemsControlled);
	DOREPLIFETIME(ARTS2DPlayerState, bIntergalacticPresence);
}

	float ARTS2DPlayerState::GetStockpile(FName Resource) const
	{
  		for (const FRTS2DResourceAmount& Entry : Stockpiles)
  		{
  			if (Entry.Resource == Resource)
  			{
  				return Entry.Amount;
  			}
  		}
  		return 0.f;
	}

	bool ARTS2DPlayerState::CanAfford(const TArray<FRTS2DResourceAmount>& Cost) const
	{
		for (const FRTS2DResourceAmount& Entry : Cost)
		{
			if (Entry.Amount > 0.f && GetStockpile(Entry.Resource) + 0.0001f < Entry.Amount)
			{
				return false;
			}
		}
		return true;
	}

	bool ARTS2DPlayerState::SpendResources(const TArray<FRTS2DResourceAmount>& Cost)
	{
		if (!CanAfford(Cost))
		{
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: spend failed, cannot afford %s"), *FormatCost(Cost).ToString());
			return false;
		}
		for (const FRTS2DResourceAmount& Entry : Cost)
		{
			if (Entry.Amount > 0.f)
			{
				ConsumeResource(Entry.Resource, Entry.Amount);
			}
		}
		return true;
	}

	void ARTS2DPlayerState::RefundResources(const TArray<FRTS2DResourceAmount>& Cost)
	{
		for (const FRTS2DResourceAmount& Entry : Cost)
		{
			if (Entry.Amount > 0.f)
			{
				AddResource(Entry.Resource, Entry.Amount);
			}
		}
	}

	float ARTS2DPlayerState::GetIncomeRate(FName Resource) const
	{
		for (const FRTS2DResourceAmount& Entry : IncomeRates)
		{
			if (Entry.Resource == Resource)
			{
				return Entry.Amount;
			}
		}
		return 0.f;
	}

	float ARTS2DPlayerState::GetUpkeepRate(FName Resource) const
	{
		for (const FRTS2DResourceAmount& Entry : UpkeepRates)
		{
			if (Entry.Resource == Resource)
			{
				return Entry.Amount;
			}
		}
		return 0.f;
	}

	bool ARTS2DPlayerState::LookupResourceDef(FName Resource, FRTS2DResourceDef& OutDef)
	{
		const UDataTable* Table = LoadResourceTable();
		if (!Table || Resource.IsNone())
		{
			return false;
		}
		if (const FRTS2DResourceDef* Row = Table->FindRow<FRTS2DResourceDef>(Resource, TEXT("RTS2D"), false))
		{
			OutDef = *Row;
			return true;
		}
		return false;
	}

	bool ARTS2DPlayerState::LookupRecipe(FName RecipeId, FRTS2DRecipeDef& OutDef)
	{
		const UDataTable* Table = LoadRecipeTable();
		if (!Table || RecipeId.IsNone())
		{
			return false;
		}
		if (const FRTS2DRecipeDef* Row = Table->FindRow<FRTS2DRecipeDef>(RecipeId, TEXT("RTS2D"), false))
		{
			OutDef = *Row;
			return true;
		}
		return false;
	}

	FText ARTS2DPlayerState::GetResourceDisplayName(FName Resource)
	{
		FRTS2DResourceDef Def;
		if (LookupResourceDef(Resource, Def) && !Def.DisplayName.IsEmpty())
		{
			return Def.DisplayName;
		}
		return FText::FromName(Resource);
	}

	UTexture2D* ARTS2DPlayerState::GetResourceIcon(FName Resource)
	{
		if (Resource.IsNone())
		{
			return nullptr;
		}
		static TMap<FName, TWeakObjectPtr<UTexture2D>> IconCache;
		if (const TWeakObjectPtr<UTexture2D>* Cached = IconCache.Find(Resource))
		{
			return Cached->Get();
		}
		FString Safe;
		const FString Id = Resource.ToString();
		for (const TCHAR Ch : Id)
		{
			if (FChar::IsAlnum(Ch))
			{
				Safe.AppendChar(Ch);
			}
			else if (!Safe.EndsWith(TEXT("_")))
			{
				Safe.AppendChar(TEXT('_'));
			}
		}
		while (Safe.EndsWith(TEXT("_")))
		{
			Safe.LeftChopInline(1);
		}
		const FString Name = FString::Printf(TEXT("T_IcoRes_%s"), *Safe);
		const FString Path = FString::Printf(TEXT("/Game/RTS2D/UI/Icons/Resources/%s.%s"), *Name, *Name);
		UTexture2D* Icon = LoadObject<UTexture2D>(nullptr, *Path);
		IconCache.Add(Resource, Icon);
		return Icon;
	}

	FText ARTS2DPlayerState::FormatCost(const TArray<FRTS2DResourceAmount>& Cost)
	{
		FString Text;
		for (const FRTS2DResourceAmount& Entry : Cost)
		{
			if (Entry.Amount <= 0.f || Entry.Resource.IsNone())
			{
				continue;
			}
			if (!Text.IsEmpty())
			{
				Text += TEXT(", ");
			}
			const float Amount = Entry.Amount;
			const FString AmountText = FMath::IsNearlyEqual(Amount, FMath::RoundToFloat(Amount), 0.01f)
				? FString::Printf(TEXT("%.0f"), Amount)
				: FString::Printf(TEXT("%.1f"), Amount);
			Text += FString::Printf(TEXT("%s %s"), *AmountText, *GetResourceDisplayName(Entry.Resource).ToString());
		}
		return FText::FromString(Text);
	}

	float ARTS2DPlayerState::SumCost(const TArray<FRTS2DResourceAmount>& Cost)
	{
		float Total = 0.f;
		for (const FRTS2DResourceAmount& Entry : Cost)
		{
			Total += FMath::Max(0.f, Entry.Amount);
		}
		return Total;
	}

	void ARTS2DPlayerState::AddResource(FName Resource, float Amount)
	{
		if (Resource.IsNone() || Amount == 0.f)
		{
			return;
		}
  		for (FRTS2DResourceAmount& Entry : Stockpiles)
  		{
  			if (Entry.Resource == Resource)
  			{
  				Entry.Amount = FMath::Max(0.f, Entry.Amount + Amount);
  				return;
  			}
  		}
  		FRTS2DResourceAmount NewEntry;
  		NewEntry.Resource = Resource;
  		NewEntry.Amount = FMath::Max(0.f, Amount);
  		Stockpiles.Add(NewEntry);
	}

	bool ARTS2DPlayerState::ConsumeResource(FName Resource, float Amount)
	{
		if (Amount <= 0.f)
		{
			return true;
		}
  		for (FRTS2DResourceAmount& Entry : Stockpiles)
		{
  			if (Entry.Resource == Resource)
  			{
  				if (Entry.Amount < Amount)
  				{
  					return false;
  				}
  				Entry.Amount = FMath::Max(0.f, Entry.Amount - Amount);
  				return true;
  			}
		}
  		return false;
	}

	void ARTS2DPlayerState::SetStockpile(FName Resource, float Amount)
	{
  		for (FRTS2DResourceAmount& Entry : Stockpiles)
  		{
  			if (Entry.Resource == Resource)
  			{
  				Entry.Amount = FMath::Max(0.f, Amount);
  				return;
  			}
  		}
  		FRTS2DResourceAmount NewEntry;
  		NewEntry.Resource = Resource;
  		NewEntry.Amount = FMath::Max(0.f, Amount);
  		Stockpiles.Add(NewEntry);
	}

	bool ARTS2DPlayerState::LookupResearch(FName ResearchId, FRTS2DResearchDef& OutDef)
	{
		const UDataTable* Table = LoadResearchTable();
		if (!Table || ResearchId.IsNone())
		{
			return false;
		}
		if (const FRTS2DResearchDef* Row = Table->FindRow<FRTS2DResearchDef>(ResearchId, TEXT("RTS2D"), false))
		{
			OutDef = *Row;
			return true;
		}
		return false;
	}

	bool ARTS2DPlayerState::IsResearchCompleted(FName ResearchId) const
	{
		return CompletedResearch.Contains(ResearchId);
	}

	void ARTS2DPlayerState::CompleteResearch(FName ResearchId)
	{
		if (HasAuthority() && !ResearchId.IsNone() && !CompletedResearch.Contains(ResearchId))
		{
			CompletedResearch.Add(ResearchId);
			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: research completed %s"), *ResearchId.ToString());
		}
	}

	bool ARTS2DPlayerState::CanHostResearch(FName BuildingId, FName ResearchId) const
	{
		FRTS2DBuildingDef BuildingDef;
		FRTS2DResearchDef ResearchDef;
		if (!LookupBuilding(Faction, BuildingId, BuildingDef) || !LookupResearch(ResearchId, ResearchDef))
		{
			return false;
		}
		if (!BuildingDef.ResearchProjects.Contains(ResearchId))
		{
			return false;
		}
		const FString& Classification = BuildingDef.Classification;
		switch (ResearchDef.Category)
		{
		case ERTS2DResearchCategory::Infrastructure:
			return Classification.Contains(TEXT("Infrastructure"));
		case ERTS2DResearchCategory::Genetics:
			return Classification.Contains(TEXT("Genetics Research"));
		case ERTS2DResearchCategory::Cybernetics:
			return Classification.Contains(TEXT("Cybernetic"));
		}
		return false;
	}

	void ARTS2DPlayerState::GetAvailableResearch(FName BuildingId, TArray<FName>& OutResearchIds) const
	{
		OutResearchIds.Reset();
		FRTS2DBuildingDef BuildingDef;
		if (!LookupBuilding(Faction, BuildingId, BuildingDef))
		{
			return;
		}
		for (const FName& ResearchId : BuildingDef.ResearchProjects)
		{
			if (!IsResearchCompleted(ResearchId) && CanHostResearch(BuildingId, ResearchId))
			{
				OutResearchIds.Add(ResearchId);
			}
		}
	}

	FText ARTS2DPlayerState::GetResearchLockReason(FName ResearchId, FName HostBuildingId) const
	{
		FRTS2DResearchDef ResearchDef;
		if (!LookupResearch(ResearchId, ResearchDef))
		{
			return FText::FromString(TEXT("Unknown research"));
		}
		if (IsResearchCompleted(ResearchId))
		{
			return FText::FromString(TEXT("Already researched"));
		}
		if (!CanHostResearch(HostBuildingId, ResearchId))
		{
			return FText::FromString(TEXT("Not hosted here"));
		}
		for (const FName& Prerequisite : ResearchDef.RequiredResearch)
		{
			if (!IsResearchCompleted(Prerequisite))
			{
				FRTS2DResearchDef PrereqDef;
				const FText Name = LookupResearch(Prerequisite, PrereqDef) ? PrereqDef.DisplayName : FText::FromName(Prerequisite);
				return FText::FromString(FString::Printf(TEXT("Requires research %s"), *Name.ToString()));
			}
		}
		for (const FName& Required : ResearchDef.RequiredBuildings)
		{
			if (!HasBuilding(Required))
			{
				FRTS2DBuildingDef BuildingDef;
				const FText Name = LookupBuilding(Faction, Required, BuildingDef) ? BuildingDef.DisplayName : FText::FromName(Required);
				return FText::FromString(FString::Printf(TEXT("Requires %s"), *Name.ToString()));
			}
		}
		return FText::GetEmpty();
	}

FName ARTS2DPlayerState::GetFactionRowName(ERTS2DFaction InFaction)
{
	switch (InFaction)
	{
	case ERTS2DFaction::Artifact: return TEXT("Artifact");
	case ERTS2DFaction::Sporocae: return TEXT("Sporocae");
	case ERTS2DFaction::Reptiloid: return TEXT("Reptiloid");
	case ERTS2DFaction::Sydonian: return TEXT("Sydonian");
	}
	return TEXT("Artifact");
}

FName ARTS2DPlayerState::GetStageRowName(ERTS2DCivStage InStage)
{
	switch (InStage)
	{
	case ERTS2DCivStage::Colonial: return TEXT("Colonial");
	case ERTS2DCivStage::Planetary: return TEXT("Planetary");
	case ERTS2DCivStage::Solar: return TEXT("Solar");
	case ERTS2DCivStage::Galactic: return TEXT("Galactic");
	case ERTS2DCivStage::Intergalactic: return TEXT("Intergalactic");
	}
	return TEXT("Colonial");
}

bool ARTS2DPlayerState::LookupFactionDef(ERTS2DFaction InFaction, FRTS2DFactionDef& OutDef)
{
	const UDataTable* Table = LoadFactionTable();
	if (!Table)
	{
		return false;
	}
	if (const FRTS2DFactionDef* Row = Table->FindRow<FRTS2DFactionDef>(GetFactionRowName(InFaction), TEXT("RTS2D"), false))
	{
		OutDef = *Row;
		return true;
	}
	return false;
}

bool ARTS2DPlayerState::LookupStageDef(ERTS2DCivStage InStage, FRTS2DStageDef& OutDef)
{
	const UDataTable* Table = LoadStageTable();
	if (!Table)
	{
		return false;
	}
	if (const FRTS2DStageDef* Row = Table->FindRow<FRTS2DStageDef>(GetStageRowName(InStage), TEXT("RTS2D"), false))
	{
		OutDef = *Row;
		return true;
	}
	return false;
}

	bool ARTS2DPlayerState::LookupFactionUnit(ERTS2DFaction InFaction, FName UnitId, FRTS2DFactionUnitDef& OutDef)
	{
		const UDataTable* Table = LoadFactionUnitTable();
		if (!Table || UnitId.IsNone())
		{
			return false;
		}
		if (const FRTS2DFactionUnitDef* Row = Table->FindRow<FRTS2DFactionUnitDef>(UnitId, TEXT("RTS2D"), false))
		{
			if (Row->Faction != InFaction)
			{
				return false;
			}
			OutDef = *Row;
			return true;
		}
		return false;
	}

	bool ARTS2DPlayerState::LookupBuilding(ERTS2DFaction InFaction, FName BuildingId, FRTS2DBuildingDef& OutDef)
	{
		const UDataTable* Table = LoadBuildingTable();
		if (!Table || BuildingId.IsNone())
		{
			return false;
		}
		if (const FRTS2DBuildingDef* Row = Table->FindRow<FRTS2DBuildingDef>(BuildingId, TEXT("RTS2D"), false))
		{
			if (Row->Faction != InFaction)
			{
				return false;
			}
			OutDef = *Row;
			return true;
		}
		return false;
	}

	FName ARTS2DPlayerState::GetDefaultUnitForRole(ERTS2DFaction InFaction, FName RoleRow)
	{
		const UDataTable* Table = LoadFactionUnitTable();
		if (!Table || RoleRow.IsNone())
		{
			return NAME_None;
		}

		FName Best = NAME_None;
		int32 BestTier = MAX_int32;
		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			const FRTS2DFactionUnitDef* Row = reinterpret_cast<const FRTS2DFactionUnitDef*>(Pair.Value);
			if (!Row || Row->Faction != InFaction || Row->RoleRow != RoleRow)
			{
				continue;
			}
			if (Row->Tier < BestTier)
			{
				BestTier = Row->Tier;
				Best = Pair.Key;
			}
		}
		return Best;
	}

	FName ARTS2DPlayerState::GetDefaultBuildingForRole(ERTS2DFaction InFaction, FName RoleRow)
	{
		const UDataTable* Table = LoadBuildingTable();
		if (!Table || RoleRow.IsNone())
		{
			return NAME_None;
		}

		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			const FRTS2DBuildingDef* Row = reinterpret_cast<const FRTS2DBuildingDef*>(Pair.Value);
			if (Row && Row->Faction == InFaction && Row->RoleRow == RoleRow)
			{
				return Pair.Key;
			}
		}
		return NAME_None;
	}

	bool ARTS2DPlayerState::HasBuilding(FName BuildingId) const
	{
		if (BuildingId.IsNone() || !GetWorld())
		{
			return false;
		}
		for (TActorIterator<ARTS2DBuilding> It(GetWorld()); It; ++It)
		{
			const ARTS2DBuilding* Building = *It;
			if (IsValid(Building) && !Building->bIsPreview && Building->Team == ERTS2DTeam::Player && Building->BuildingId == BuildingId)
			{
				return true;
			}
		}
		return false;
	}

	bool ARTS2DPlayerState::IsBuildingUnlocked(FName BuildingId) const
	{
		FRTS2DBuildingDef Def;
		if (!LookupBuilding(Faction, BuildingId, Def))
		{
			return false;
		}
		if (!MeetsStage(CivStage, Def.RequiredStage))
		{
			return false;
		}
		for (const FName& Prerequisite : Def.Prerequisites)
		{
			if (!HasBuilding(Prerequisite))
			{
				return false;
			}
		}
  		for (const FName& Research : Def.RequiredResearch)
  		{
  			if (!IsResearchCompleted(Research))
  			{
  				return false;
  			}
  		}
		return true;
	}

	bool ARTS2DPlayerState::IsUnitUnlocked(FName UnitId) const
	{
		FRTS2DFactionUnitDef Def;
		if (!LookupFactionUnit(Faction, UnitId, Def))
		{
			return false;
		}
		if (!MeetsStage(CivStage, Def.RequiredStage))
		{
			return false;
		}
		for (const FName& Required : Def.RequiredBuildings)
		{
			if (!HasBuilding(Required))
			{
				return false;
			}
		}
  		for (const FName& Research : Def.RequiredResearch)
  		{
  			if (!IsResearchCompleted(Research))
  			{
  				return false;
  			}
  		}
		return true;
	}

	void ARTS2DPlayerState::GetBuildableBuildings(TArray<FName>& OutBuildingIds) const
	{
		OutBuildingIds.Reset();
		const UDataTable* Table = LoadBuildingTable();
		if (!Table)
		{
			return;
		}

		TArray<TPair<float, FName>> Sorted;
		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			const FRTS2DBuildingDef* Row = reinterpret_cast<const FRTS2DBuildingDef*>(Pair.Value);
			if (!Row || Row->Faction != Faction)
			{
				continue;
			}
			const FName RowName = Pair.Key;
			if (IsBuildingUnlocked(RowName))
			{
				Sorted.Add(TPair<float, FName>(SumCost(Row->Cost), RowName));
			}
		}
		Sorted.Sort([](const TPair<float, FName>& A, const TPair<float, FName>& B)
		{
			return A.Key == B.Key ? A.Value.ToString() < B.Value.ToString() : A.Key < B.Key;
		});
		for (const TPair<float, FName>& Entry : Sorted)
		{
			OutBuildingIds.Add(Entry.Value);
		}
	}

	void ARTS2DPlayerState::GetFactionBuildings(TArray<FName>& OutBuildingIds) const
	{
		OutBuildingIds.Reset();
		const UDataTable* Table = LoadBuildingTable();
		if (!Table)
		{
			return;
		}

		TArray<TPair<float, FName>> Sorted;
		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			const FRTS2DBuildingDef* Row = reinterpret_cast<const FRTS2DBuildingDef*>(Pair.Value);
			if (Row && Row->Faction == Faction)
			{
				Sorted.Add(TPair<float, FName>(SumCost(Row->Cost), Pair.Key));
			}
		}
		Sorted.Sort([](const TPair<float, FName>& A, const TPair<float, FName>& B)
		{
			return A.Key == B.Key ? A.Value.ToString() < B.Value.ToString() : A.Key < B.Key;
		});
		for (const TPair<float, FName>& Entry : Sorted)
		{
			OutBuildingIds.Add(Entry.Value);
		}
	}

	FText ARTS2DPlayerState::GetBuildingLockReason(FName BuildingId) const
	{
		FRTS2DBuildingDef Def;
		if (!LookupBuilding(Faction, BuildingId, Def))
		{
			return FText::FromString(TEXT("Unavailable"));
		}
		if (!MeetsStage(CivStage, Def.RequiredStage))
		{
			return FText::FromString(FString::Printf(TEXT("Requires %s stage"), *GetStageRowName(Def.RequiredStage).ToString()));
		}
		for (const FName& Prerequisite : Def.Prerequisites)
		{
			if (!HasBuilding(Prerequisite))
			{
				FRTS2DBuildingDef PreDef;
				const FText Name = LookupBuilding(Faction, Prerequisite, PreDef) ? PreDef.DisplayName : FText::FromName(Prerequisite);
				return FText::FromString(FString::Printf(TEXT("Requires %s"), *Name.ToString()));
			}
		}
  		for (const FName& Research : Def.RequiredResearch)
  		{
  			if (!IsResearchCompleted(Research))
  			{
  				FRTS2DResearchDef ResearchDef;
  				const FText Name = LookupResearch(Research, ResearchDef) ? ResearchDef.DisplayName : FText::FromName(Research);
  				return FText::FromString(FString::Printf(TEXT("Requires research %s"), *Name.ToString()));
  			}
  		}
		return FText::GetEmpty();
	}

	FText ARTS2DPlayerState::GetUnitLockReason(FName UnitId) const
	{
		FRTS2DFactionUnitDef Def;
		if (!LookupFactionUnit(Faction, UnitId, Def))
		{
			return FText::FromString(TEXT("Unavailable"));
		}
		if (!MeetsStage(CivStage, Def.RequiredStage))
		{
			return FText::FromString(FString::Printf(TEXT("Requires %s stage"), *GetStageRowName(Def.RequiredStage).ToString()));
		}
		for (const FName& Required : Def.RequiredBuildings)
		{
			if (!HasBuilding(Required))
			{
				FRTS2DBuildingDef BuildingDef;
				const FText Name = LookupBuilding(Faction, Required, BuildingDef) ? BuildingDef.DisplayName : FText::FromName(Required);
				return FText::FromString(FString::Printf(TEXT("Requires %s"), *Name.ToString()));
			}
		}
  		for (const FName& Research : Def.RequiredResearch)
  		{
  			if (!IsResearchCompleted(Research))
  			{
  				FRTS2DResearchDef ResearchDef;
  				const FText Name = LookupResearch(Research, ResearchDef) ? ResearchDef.DisplayName : FText::FromName(Research);
  				return FText::FromString(FString::Printf(TEXT("Requires research %s"), *Name.ToString()));
  			}
  		}
		return FText::GetEmpty();
	}

	void ARTS2DPlayerState::GetTrainableUnits(FName BuildingId, TArray<FName>& OutUnitIds) const
	{
		OutUnitIds.Reset();
		FRTS2DBuildingDef BuildingDef;
		if (!LookupBuilding(Faction, BuildingId, BuildingDef))
		{
			return;
		}
		for (const FName& UnitId : BuildingDef.ProducedUnits)
		{
			if (IsUnitUnlocked(UnitId))
			{
				OutUnitIds.Add(UnitId);
			}
		}
	}

FText ARTS2DPlayerState::GetRoleLabel(const FRTS2DFactionDef& FactionDef, FName DefRow)
{
	if (DefRow == FName(TEXT("Worker"))) { return FactionDef.WorkerLabel; }
	if (DefRow == FName(TEXT("Soldier"))) { return FactionDef.SoldierLabel; }
	if (DefRow == FName(TEXT("Raider"))) { return FactionDef.RaiderLabel; }
	if (DefRow == FName(TEXT("HQ"))) { return FactionDef.HeadquarterLabel; }
	if (DefRow == FName(TEXT("Barracks"))) { return FactionDef.ProductionLabel; }
	return FText::GetEmpty();
}

ERTS2DFaction ARTS2DPlayerState::GetRivalFaction(ERTS2DFaction InFaction)
{
	switch (InFaction)
	{
	case ERTS2DFaction::Artifact: return ERTS2DFaction::Sydonian;
	case ERTS2DFaction::Sydonian: return ERTS2DFaction::Artifact;
	case ERTS2DFaction::Sporocae: return ERTS2DFaction::Reptiloid;
	case ERTS2DFaction::Reptiloid: return ERTS2DFaction::Sporocae;
	}
	return ERTS2DFaction::Sydonian;
}

FText ARTS2DPlayerState::GetFactionDisplayName() const
{
	FRTS2DFactionDef Def;
	if (LookupFactionDef(Faction, Def) && !Def.DisplayName.IsEmpty())
	{
		return Def.DisplayName;
	}

	switch (Faction)
	{
	case ERTS2DFaction::Artifact: return NSLOCTEXT("RTS2D", "FactionArtifact", "The Artifact");
	case ERTS2DFaction::Sporocae: return NSLOCTEXT("RTS2D", "FactionSporocae", "Sporocae");
	case ERTS2DFaction::Reptiloid: return NSLOCTEXT("RTS2D", "FactionReptiloid", "Reptiloid Clans");
	case ERTS2DFaction::Sydonian: return NSLOCTEXT("RTS2D", "FactionSydonian", "Sydonian Conglomerate");
	}
	return FText::GetEmpty();
}

FText ARTS2DPlayerState::GetCivStageDisplayName() const
{
	FRTS2DStageDef Def;
	if (LookupStageDef(CivStage, Def) && !Def.DisplayName.IsEmpty())
	{
		return Def.DisplayName;
	}

	switch (CivStage)
	{
	case ERTS2DCivStage::Colonial: return NSLOCTEXT("RTS2D", "StageColonial", "Colonial");
	case ERTS2DCivStage::Planetary: return NSLOCTEXT("RTS2D", "StagePlanetary", "Planetary");
	case ERTS2DCivStage::Solar: return NSLOCTEXT("RTS2D", "StageSolar", "Solar");
	case ERTS2DCivStage::Galactic: return NSLOCTEXT("RTS2D", "StageGalactic", "Galactic");
	case ERTS2DCivStage::Intergalactic: return NSLOCTEXT("RTS2D", "StageIntergalactic", "Intergalactic");
	}
	return FText::GetEmpty();
}

void ARTS2DPlayerState::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}

	RecomputeCivilizationStage();
	IncomeRates.Reset();
	UpkeepRates.Reset();
	float PopulationCapacity = 0.f;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ARTS2DBuilding> It(World); It; ++It)
		{
			ARTS2DBuilding* Building = *It;
			if (!IsValid(Building) || Building->bIsPreview || Building->Team != ERTS2DTeam::Player || Building->IsUnderConstruction() || Building->Health <= 0.f)
			{
				continue;
			}
			const FRTS2DBuildingDef& BuildingDef = Building->GetBuildingDef();
			bool bCanPayUpkeep = true;
			for (const FRTS2DResourceAmount& Cost : BuildingDef.Upkeep)
			{
				if (Cost.Amount > 0.f && GetStockpile(Cost.Resource) < Cost.Amount)
				{
					bCanPayUpkeep = false;
					break;
				}
			}
			if (!bCanPayUpkeep)
			{
				Building->SetUpkeepDelinquent(true);
				continue;
			}
			Building->SetUpkeepDelinquent(false);
			for (const FRTS2DResourceAmount& Cost : BuildingDef.Upkeep)
			{
				if (Cost.Amount > 0.f)
				{
					ConsumeResource(Cost.Resource, Cost.Amount * DeltaSeconds);
					RTS2DAddRate(UpkeepRates, Cost.Resource, Cost.Amount);
				}
			}
			TArray<FName> Resources;
			TArray<float> Rates;
			Building->ComputeProductionRates(Resources, Rates);
			for (int32 Index = 0; Index < Resources.Num(); ++Index)
			{
				if (Resources[Index] == FName(TEXT("Population")))
				{
					PopulationCapacity += Rates[Index];
				}
				else
				{
					AddResource(Resources[Index], Rates[Index] * DeltaSeconds);
					RTS2DAddRate(IncomeRates, Resources[Index], Rates[Index]);
				}
			}
			if (!Building->IsRecipeStarved())
			{
				for (const FName& RecipeId : BuildingDef.Recipes)
				{
					FRTS2DRecipeDef RecipeDef;
					if (!LookupRecipe(RecipeId, RecipeDef))
					{
						continue;
					}
					for (const FRTS2DResourceAmount& Input : RecipeDef.Inputs)
					{
						if (Input.Amount > 0.f)
						{
							RTS2DAddRate(UpkeepRates, Input.Resource, Input.Amount);
						}
					}
					for (const FRTS2DResourceAmount& Output : RecipeDef.Outputs)
					{
						if (Output.Amount > 0.f)
						{
							RTS2DAddRate(IncomeRates, Output.Resource, Output.Amount);
						}
					}
				}
			}
		}
	}
	SupplyCap = FMath::Max(20, 20 + FMath::RoundToInt(PopulationCapacity));
}
void ARTS2DPlayerState::SetFaction(ERTS2DFaction NewFaction)
{
	if (!HasAuthority())
	{
		return;
	}

	Faction = NewFaction;
	const ERTS2DFaction Rival = GetRivalFaction(NewFaction);

	if (ARTS2DGameState* GS = GetWorld() ? GetWorld()->GetGameState<ARTS2DGameState>() : nullptr)
	{
		GS->SetEnemyFaction(Rival);
	}

	FRTS2DFactionDef PlayerDef;
	FRTS2DFactionDef RivalDef;
	const bool bHasPlayerDef = LookupFactionDef(Faction, PlayerDef);
	const bool bHasRivalDef = LookupFactionDef(Rival, RivalDef);

	for (TActorIterator<ARTS2DUnit> It(GetWorld()); It; ++It)
	{
		if (!IsValid(*It))
		{
			continue;
		}
		if (It->GetTeam() == ERTS2DTeam::Player && bHasPlayerDef)
		{
			It->ApplyFactionDoctrine(PlayerDef);
		}
		else if (It->GetTeam() == ERTS2DTeam::Enemy && bHasRivalDef)
		{
			It->ApplyFactionDoctrine(RivalDef);
		}
	}
	for (TActorIterator<ARTS2DBuilding> It(GetWorld()); It; ++It)
	{
		if (!IsValid(*It))
		{
			continue;
		}
		if (It->Team == ERTS2DTeam::Player && bHasPlayerDef)
		{
			It->ApplyFactionDoctrine(PlayerDef);
		}
		else if (It->Team == ERTS2DTeam::Enemy && bHasRivalDef)
		{
			It->ApplyFactionDoctrine(RivalDef);
		}
	}

	RecomputeCivilizationStage();
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: faction %s, rival %s"),
		*GetFactionRowName(Faction).ToString(), *GetFactionRowName(Rival).ToString());
}

void ARTS2DPlayerState::RegisterBodyConquered(int32 Count)
{
	BodiesControlled = FMath::Clamp(BodiesControlled + FMath::Max(0, Count), 0, FMath::Max(0, BodiesTotal));
	RecomputeCivilizationStage();
}

void ARTS2DPlayerState::RegisterSystemConquered(int32 Count)
{
	SystemsControlled = FMath::Clamp(SystemsControlled + FMath::Max(0, Count), 0, FMath::Max(0, SystemsTotal));
	RecomputeCivilizationStage();
}

void ARTS2DPlayerState::RegisterGalaxyConquered(int32 Count)
{
	if (Count > 0)
	{
		SystemsControlled = SystemsTotal;
	}
	RecomputeCivilizationStage();
}

void ARTS2DPlayerState::SetIntergalacticPresence(bool bPresent)
{
	bIntergalacticPresence = bPresent;
	RecomputeCivilizationStage();
}

void ARTS2DPlayerState::SetBoardControlOverride(float Percent)
{
	ControlOverride = Percent < 0.f ? -1.f : FMath::Clamp(Percent, 0.f, 1.f);
	RecomputeCivilizationStage();
}

void ARTS2DPlayerState::RecomputeCivilizationStage()
{
	if (!HasAuthority())
	{
		return;
	}

	float Control = ControlOverride;
	if (Control < 0.f)
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ARTS2DBoard> It(World); It; ++It)
			{
				int32 OwnedCells = 0;
				int32 TotalCells = 0;
				Control = It->ComputeTeamControlPercent(ERTS2DTeam::Player, ControlInfluenceRadius, OwnedCells, TotalCells);
				break;
			}
		}
	}
	BoardControlPercent = FMath::Clamp(Control < 0.f ? 0.f : Control, 0.f, 1.f);

	for (int32 Guard = 0; Guard < 5; ++Guard)
	{
		FRTS2DStageDef StageDef;
		if (!LookupStageDef(CivStage, StageDef))
		{
			StageProgress = 1.f;
			break;
		}

		StageObjectiveLabel = StageDef.ObjectiveLabel;

		const float Required = FMath::Max(0.f, StageDef.Threshold);
		float Actual = 0.f;
		bool bMet = false;

		switch (StageDef.Metric)
		{
		case ERTS2DStageMetric::BoardControl:
			Actual = BoardControlPercent;
			bMet = Actual >= Required;
			break;
		case ERTS2DStageMetric::Bodies:
			Actual = BodiesTotal > 0 ? static_cast<float>(BodiesControlled) / static_cast<float>(BodiesTotal) : 0.f;
			bMet = Actual >= Required;
			break;
		case ERTS2DStageMetric::Systems:
			Actual = SystemsTotal > 0 ? static_cast<float>(SystemsControlled) / static_cast<float>(SystemsTotal) : 0.f;
			bMet = Actual >= Required;
			break;
		case ERTS2DStageMetric::Galaxy:
			Actual = SystemsTotal > 0 ? static_cast<float>(SystemsControlled) / static_cast<float>(SystemsTotal) : 0.f;
			bMet = Actual >= 1.f - KINDA_SMALL_NUMBER && bIntergalacticPresence;
			break;
		case ERTS2DStageMetric::Intergalactic:
			Actual = bIntergalacticPresence ? 1.f : 0.f;
			bMet = bIntergalacticPresence;
			break;
		}

		const bool bWholeGalaxyMetric = StageDef.Metric == ERTS2DStageMetric::Galaxy || StageDef.Metric == ERTS2DStageMetric::Intergalactic;
		StageProgress = bWholeGalaxyMetric
			? FMath::Clamp(Actual, 0.f, 1.f)
			: (Required > 0.f ? FMath::Clamp(Actual / Required, 0.f, 1.f) : (bMet ? 1.f : 0.f));

		if (!bMet)
		{
			break;
		}
		if (CivStage == ERTS2DCivStage::Intergalactic)
		{
			StageProgress = 1.f;
			break;
		}

		CivStage = static_cast<ERTS2DCivStage>(static_cast<uint8>(CivStage) + 1);
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: civilization advanced to %s (control %.0f%%, bodies %d/%d, systems %d/%d, intergalactic %d)"),
			*GetStageRowName(CivStage).ToString(), BoardControlPercent * 100.f,
			BodiesControlled, BodiesTotal, SystemsControlled, SystemsTotal, bIntergalacticPresence ? 1 : 0);
	}
}
