#include "RTS2D/RTS2DBuilding.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/DataTable.h"
 	#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "RTS2D/RTS2DGameState.h"
#include "RTS2D/RTS2DLog.h"
#include "RTS2D/RTS2DBoard.h"
#include "RTS2D/RTS2DPlayerState.h"
  #include "RTS2D/RTS2DPathGrid.h"
#include "RTS2D/RTS2DUnit.h"
#include "RTS2D/RTS2DVisuals.h"
#include "UObject/ConstructorHelpers.h"

 	namespace
 	{
 		FName RTS2DShareKey(int32 ColumnIndex, int32 GroupId, FName Resource)
 		{
 			return FName(*FString::Printf(TEXT("%d:%d:%s"), ColumnIndex, GroupId, *Resource.ToString()));
 		}

 		bool RTS2DBuildingIsWorker(const ARTS2DUnit* Unit, const ARTS2DPlayerState* PS)
 		{
 			if (!IsValid(Unit))
 			{
 				return false;
 			}
 			if (Unit->GetDefRow().ToString().Contains(TEXT("Worker")))
 			{
 				return true;
 			}
 			if (PS)
 			{
 				FRTS2DFactionUnitDef UnitDef;
 				if (ARTS2DPlayerState::LookupFactionUnit(PS->GetFaction(), Unit->GetUnitId(), UnitDef))
 				{
 					return UnitDef.bIsWorker;
 				}
 			}
 			return false;
 		}
 	}

ARTS2DBuilding::ARTS2DBuilding()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetRelativeLocation(FVector(0.f, 0.f, 8.f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetGenerateOverlapEvents(false);
	Body->SetCastShadow(false);

	FootprintOutline = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FootprintOutline"));
	FootprintOutline->SetupAttachment(Root);
	FootprintOutline->SetRelativeLocation(FVector(0.f, 0.f, 3.f));
	FootprintOutline->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FootprintOutline->SetGenerateOverlapEvents(false);
	FootprintOutline->SetCastShadow(false);
	FootprintOutline->SetVisibility(false);
	FootprintOutline->SetMobility(EComponentMobility::Movable);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneMesh.Succeeded())
	{
		Body->SetStaticMesh(PlaneMesh.Object);
		FootprintOutline->SetStaticMesh(PlaneMesh.Object);
	}

	PickSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickSphere"));
	PickSphere->SetupAttachment(Root);
	PickSphere->InitSphereRadius(140.f);
	PickSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickSphere->SetCollisionObjectType(ECC_Pawn);
	PickSphere->SetCollisionResponseToAllChannels(ECR_Block);
	PickSphere->SetGenerateOverlapEvents(false);

	bReplicates = true;
	SetNetUpdateFrequency(10.f);
}

void ARTS2DBuilding::BeginPlay()
{
	Super::BeginPlay();

		if (bIsPreview)
		{
			PickSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SetActorTickEnabled(false);
			SetCanBeDamaged(false);
		}

	ApplyDef();
	BaseDef = Def;
	Faction = ResolveFaction();

	FRTS2DFactionDef FactionDef;
	if (ARTS2DPlayerState::LookupFactionDef(Faction, FactionDef))
	{
		ApplyFactionDoctrine(FactionDef);
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: building %s wears %s doctrine (hp %.0f, cost x%.2f)"),
			*DefRow.ToString(), *ARTS2DPlayerState::GetFactionRowName(Faction).ToString(), MaxHealth, CostMultiplier);
	}

	ApplyRosterVisuals();
	EnsureFootprintBlocked();
}

void ARTS2DBuilding::ApplyDef()
{
	UDataTable* Table = ARTS2DUnit::LoadDefaultDefTable();
	if (Table && ARTS2DUnit::LookupDef(Table, DefRow, Def))
	{
		MaxHealth = FMath::Max(1.f, Def.MaxHealth);
		Health = MaxHealth;
	}
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: building %s ready (hp %.0f)"), *DefRow.ToString(), MaxHealth);
}

ERTS2DFaction ARTS2DBuilding::ResolveFaction() const
{
	if (Team == ERTS2DTeam::Enemy)
	{
		const ARTS2DGameState* GS = GetWorld() ? GetWorld()->GetGameState<ARTS2DGameState>() : nullptr;
		return GS ? GS->EnemyFaction : ERTS2DFaction::Sydonian;
	}
	if (const ARTS2DPlayerState* PS = Cast<ARTS2DPlayerState>(UGameplayStatics::GetPlayerState(this, 0)))
	{
		return PS->Faction;
	}
	return ERTS2DFaction::Artifact;
}

	FName ARTS2DBuilding::ResolveBuildingId() const
	{
		if (!BuildingId.IsNone())
		{
		FRTS2DBuildingDef Validated;
		if (ARTS2DPlayerState::LookupBuilding(Faction, BuildingId, Validated))
		{
			return BuildingId;
		}
		}
		return ARTS2DPlayerState::GetDefaultBuildingForRole(Faction, DefRow);
	}

	void ARTS2DBuilding::ApplyRosterVisuals()
	{
		RTS2DVisuals::ApplySprite(Body, BodyTexture, this, BodySize, SpriteTint);
	}

void ARTS2DBuilding::ApplyFactionDoctrine(const FRTS2DFactionDef& FactionDef)
{
	const float OldMaxHealth = FMath::Max(1.f, MaxHealth);
	const float HealthRatio = FMath::Clamp(Health / OldMaxHealth, 0.f, 1.f);
		Faction = ResolveFaction();

	Def = BaseDef;
	Def.MaxHealth = FMath::Max(1.f, BaseDef.MaxHealth * FMath::Max(0.1f, FactionDef.HealthMultiplier));
	CostMultiplier = FMath::Max(0.1f, FactionDef.CostMultiplier);

	const FText RoleLabel = ARTS2DPlayerState::GetRoleLabel(FactionDef, DefRow);
	if (!RoleLabel.IsEmpty())
	{
		Def.DisplayName = RoleLabel;
	}

		const FName RosterId = ResolveBuildingId();
		FRTS2DBuildingDef RosterDef;
		if (!RosterId.IsNone() && ARTS2DPlayerState::LookupBuilding(Faction, RosterId, RosterDef))
		{
			BuildingId = RosterId;
			BuildingDef = RosterDef;
			Def = BaseDef;
			Def.DisplayName = RosterDef.DisplayName;
			Def.MaxHealth = FMath::Max(1.f, RosterDef.MaxHealth);
			CostMultiplier = 1.f;
			BodySize = RosterDef.BodySize;
			SpriteTint = RosterDef.Tint;
			bIsDropOff = bIsDropOff || RosterDef.bIsDropSite;
			if (UTexture2D* Sprite = RosterDef.Sprite.LoadSynchronous())
			{
				BodyTexture = Sprite;
			}
			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s uses roster row %s (%s, hp %.0f, %d produced units)"),
				*DefRow.ToString(), *RosterId.ToString(), *RosterDef.DisplayName.ToString(), Def.MaxHealth, BuildingDef.ProducedUnits.Num());
		}
		else
		{
			BuildingDef = FRTS2DBuildingDef();
			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: building %s has no roster row for %s, using base def"),
				*DefRow.ToString(), *ARTS2DPlayerState::GetFactionRowName(Faction).ToString());
		}

	MaxHealth = Def.MaxHealth;
	Health = FMath::Clamp(MaxHealth * (HealthRatio <= 0.f ? 1.f : HealthRatio), 1.f, MaxHealth);
		ApplyRosterVisuals();
		EnsureFootprintBlocked();
}

	TArray<FRTS2DResourceAmount> ARTS2DBuilding::GetTrainCostFor(FName InUnitId) const
{
		if (!InUnitId.IsNone())
		{
			FRTS2DFactionUnitDef RosterDef;
			if (ARTS2DPlayerState::LookupFactionUnit(Faction, InUnitId, RosterDef))
			{
				return RosterDef.Cost;
			}
		}

	if (!TrainableUnitClass)
	{
		return TArray<FRTS2DResourceAmount>();
	}

	const ARTS2DUnit* CDO = TrainableUnitClass->GetDefaultObject<ARTS2DUnit>();
	FRTS2DUnitDef UnitDef;
	UDataTable* Table = ARTS2DUnit::LoadDefaultDefTable();
	const bool bHasDef = CDO && Table && ARTS2DUnit::LookupDef(Table, CDO->GetDefRow(), UnitDef);
	TArray<FRTS2DResourceAmount> Scaled;
	if (bHasDef)
	{
		for (const FRTS2DResourceAmount& Entry : UnitDef.Cost)
		{
			FRTS2DResourceAmount ScaledEntry = Entry;
			ScaledEntry.Amount = FMath::Max(1.f, FMath::RoundToFloat(Entry.Amount * FMath::Max(0.1f, CostMultiplier)));
			Scaled.Add(ScaledEntry);
		}
	}
	return Scaled;
}

void ARTS2DBuilding::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARTS2DBuilding, Health);
  	DOREPLIFETIME(ARTS2DBuilding, bUnderConstruction);
  	DOREPLIFETIME(ARTS2DBuilding, ConstructionProgress);
  	DOREPLIFETIME(ARTS2DBuilding, ActiveBuilders);
  	DOREPLIFETIME(ARTS2DBuilding, bUpkeepDelinquent);
  	DOREPLIFETIME(ARTS2DBuilding, bRecipeStarved);
  	DOREPLIFETIME(ARTS2DBuilding, RecipeMissingInput);
  	DOREPLIFETIME(ARTS2DBuilding, ActiveResearchId);
  	DOREPLIFETIME(ARTS2DBuilding, ResearchRemaining);
  	DOREPLIFETIME(ARTS2DBuilding, ResearchTotal);
}

void ARTS2DBuilding::OnRep_Health()
{
}

	bool ARTS2DBuilding::TrainUnit(FName InUnitId)
{
		if (!HasAuthority())
	{
		return false;
	}
  		if (!IsOperational())
  		{
  			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: %s cannot train while inactive"), *BuildingDef.DisplayName.ToString());
  			return false;
  		}

	ARTS2DPlayerState* PS = Cast<ARTS2DPlayerState>(UGameplayStatics::GetPlayerState(this, 0));
	FRTS2DUnitDef UnitDef;
	UDataTable* Table = ARTS2DUnit::LoadDefaultDefTable();
		FRTS2DFactionUnitDef RosterDef;
		const bool bHasRoster = !InUnitId.IsNone() && ARTS2DPlayerState::LookupFactionUnit(Faction, InUnitId, RosterDef);
		if (!bHasRoster && !TrainableUnitClass)
		{
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: %s has nothing to train"), *DefRow.ToString());
			return false;
		}
		if (PS && bHasRoster && !PS->IsUnitUnlocked(InUnitId))
		{
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: %s is locked"), *InUnitId.ToString());
			return false;
		}

		const ARTS2DUnit* CDO = TrainableUnitClass ? TrainableUnitClass->GetDefaultObject<ARTS2DUnit>() : nullptr;
		const FName Row = CDO ? CDO->GetDefRow() : FName(TEXT("Soldier"));
		const bool bHasDef = Table && ARTS2DUnit::LookupDef(Table, Row, UnitDef);

		const TArray<FRTS2DResourceAmount> Cost = GetTrainCostFor(InUnitId);
	if (PS && !PS->SpendResources(Cost))
	{
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: not enough resources for %s (%s)"), *InUnitId.ToString(), *ARTS2DPlayerState::FormatCost(Cost).ToString());
		return false;
	}

	FRTS2DProductionOrder Order;
		Order.UnitClass = TrainableUnitClass;
		Order.UnitId = InUnitId;
		Order.Label = bHasRoster ? RosterDef.DisplayName : (CDO ? CDO->GetDisplayName() : FText::FromName(Row));
	Order.Cost = Cost;
		Order.Total = bHasRoster ? FMath::Max(0.5f, RosterDef.TrainSeconds) : (bHasDef ? FMath::Max(0.5f, UnitDef.BuildSeconds) : 5.f);
	Order.Remaining = Order.Total;
	Queue.Add(Order);

		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: train queued %s (%.1fs, cost %s)"), *InUnitId.ToString(), Order.Total, *ARTS2DPlayerState::FormatCost(Cost).ToString());
	return true;
}

float ARTS2DBuilding::GetProductionProgress() const
{
	if (Queue.Num() == 0 || Queue[0].Total <= 0.f)
	{
		return 0.f;
	}
	return 1.f - FMath::Clamp(Queue[0].Remaining / Queue[0].Total, 0.f, 1.f);
}

float ARTS2DBuilding::GetQueueItemProgress(int32 Index) const
{
	if (!Queue.IsValidIndex(Index) || Queue[Index].Total <= 0.f)
	{
		return 0.f;
	}
	return 1.f - FMath::Clamp(Queue[Index].Remaining / Queue[Index].Total, 0.f, 1.f);
}

FText ARTS2DBuilding::GetQueueItemName(int32 Index) const
{
	return Queue.IsValidIndex(Index) ? Queue[Index].Label : FText::GetEmpty();
}

	UTexture2D* ARTS2DBuilding::GetQueueItemIcon(int32 Index) const
	{
		if (!Queue.IsValidIndex(Index))
		{
			return nullptr;
		}
		FRTS2DFactionUnitDef RosterDef;
		if (!Queue[Index].UnitId.IsNone() && ARTS2DPlayerState::LookupFactionUnit(Faction, Queue[Index].UnitId, RosterDef))
		{
			return RosterDef.Sprite.LoadSynchronous();
		}
		if (Queue[Index].UnitClass)
		{
			if (const ARTS2DUnit* CDO = Queue[Index].UnitClass->GetDefaultObject<ARTS2DUnit>())
			{
				return CDO->BodyTexture;
			}
		}
		return nullptr;
	}

void ARTS2DBuilding::SetRallyLocation(const FVector& WorldLocation)
{
	RallyLocation = WorldLocation - GetActorLocation();
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s rally set to (%.0f, %.0f)"), *DefRow.ToString(), WorldLocation.X, WorldLocation.Y);
}

bool ARTS2DBuilding::CancelProduction()
{
	if (!HasAuthority() || Queue.Num() == 0)
	{
		return false;
	}

	const TArray<FRTS2DResourceAmount> Refund = Queue[0].Cost;
	Queue.RemoveAt(0);
	if (Refund.Num() > 0)
	{
		if (ARTS2DPlayerState* PS = Cast<ARTS2DPlayerState>(UGameplayStatics::GetPlayerState(this, 0)))
		{
			PS->RefundResources(Refund);
		}
	}
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: production cancelled, %s refunded"), *ARTS2DPlayerState::FormatCost(Refund).ToString());
	return true;
}

void ARTS2DBuilding::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

  	if (!HasAuthority() || bIsPreview)
	{
		return;
	}

	EnsureFootprintBlocked();

  	if (bUnderConstruction)
  	{
  		TickConstruction(DeltaSeconds);
  		return;
  	}

  	if (bUpkeepDelinquent)
  	{
  		return;
  	}

  	TickRecipes(DeltaSeconds);
  	TickResearch(DeltaSeconds);

  	if (Queue.Num() > 0)
	{
  		Queue[0].Remaining -= DeltaSeconds;
  		if (Queue[0].Remaining <= 0.f)
  		{
  			FinishProduction();
  		}
	}
}

 	bool ARTS2DBuilding::IsOperational() const
 	{
  	return !bIsPreview && !bUnderConstruction && !bUpkeepDelinquent && Health > 0.f;
  }

 	void ARTS2DBuilding::BeginConstruction()
 	{
 		bUnderConstruction = true;
 		ConstructionProgress = 0.f;
 		ActiveBuilders = 0;
 	}

 	void ARTS2DBuilding::SetUpkeepDelinquent(bool bDelinquent)
 	{
  	if (bUpkeepDelinquent == bDelinquent)
  	{
  		return;
  	}
  	bUpkeepDelinquent = bDelinquent;
  	UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: %s upkeep %s"), *BuildingDef.DisplayName.ToString(),
  		bDelinquent ? TEXT("unpaid, building inactive") : TEXT("restored"));
  }

 	const TArray<FRTS2DResourceRate>* ARTS2DBuilding::GetResourceColumn(int32 ColumnIndex) const
 	{
  	switch (ColumnIndex)
  	{
  	case 0: return &BuildingDef.ResourcesProduced;
  	case 1: return &BuildingDef.ResourcesHarvested;
  	case 2: return &BuildingDef.ResourcesProcessed;
  	default: return nullptr;
  	}
  }

 	void ARTS2DBuilding::ComputeProductionRates(TArray<FName>& OutResources, TArray<float>& OutRates) const
 	{
  	OutResources.Reset();
  	OutRates.Reset();
  	for (int32 ColumnIndex = 0; ColumnIndex < 3; ++ColumnIndex)
  	{
  		const TArray<FRTS2DResourceRate>* Column = GetResourceColumn(ColumnIndex);
  		if (!Column)
  		{
  			continue;
  		}
  		for (const FRTS2DResourceRate& Entry : *Column)
  		{
  			float Rate = Entry.MaxPerSecond;
  			if (Entry.SharedGroup >= 0)
  			{
  				float TotalWeight = 0.f;
  				for (const FRTS2DResourceRate& Other : *Column)
  				{
  					if (Other.SharedGroup == Entry.SharedGroup)
  					{
  						const float* Weight = ProductionShares.Find(RTS2DShareKey(ColumnIndex, Entry.SharedGroup, Other.Resource));
  						TotalWeight += Weight ? *Weight : 1.f;
  					}
  				}
  				const float* MyWeight = ProductionShares.Find(RTS2DShareKey(ColumnIndex, Entry.SharedGroup, Entry.Resource));
  				const float Weight = MyWeight ? *MyWeight : 1.f;
  				Rate = TotalWeight > KINDA_SMALL_NUMBER ? Entry.SharedCapacityPerSecond * Weight / TotalWeight : 0.f;
  				if (Entry.MaxPerSecond > 0.f)
  				{
  					Rate = FMath::Min(Rate, Entry.MaxPerSecond);
  				}
  			}
  			if (Rate <= KINDA_SMALL_NUMBER || Entry.Resource.IsNone())
  			{
  				continue;
  			}
  			const int32 Existing = OutResources.IndexOfByKey(Entry.Resource);
  			if (Existing != INDEX_NONE)
  			{
  				OutRates[Existing] += Rate;
  			}
  			else
  			{
  				OutResources.Add(Entry.Resource);
  				OutRates.Add(Rate);
  			}
  		}
  	}
  }

 	void ARTS2DBuilding::SetProductionShareFocus(int32 ColumnIndex, int32 GroupId, FName Resource)
 	{
  		if (!HasAuthority())
  		{
  			return;
  		}
  		const TArray<FRTS2DResourceRate>* Column = GetResourceColumn(ColumnIndex);
  		if (!Column)
  		{
  			return;
  		}
  		bool bFound = false;
  		for (const FRTS2DResourceRate& Entry : *Column)
  		{
  			if (Entry.SharedGroup != GroupId)
  			{
  				continue;
  			}
  			const bool bSelected = Entry.Resource == Resource;
  			ProductionShares.FindOrAdd(RTS2DShareKey(ColumnIndex, GroupId, Entry.Resource)) = bSelected ? 1.f : 0.f;
  			bFound = bFound || bSelected;
  		}
  		if (bFound)
  		{
  			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s production column %d group %d focused on %s"), *BuildingDef.DisplayName.ToString(), ColumnIndex, GroupId, *Resource.ToString());
  		}
  	}

 	void ARTS2DBuilding::SetProductionShareEven(int32 ColumnIndex, int32 GroupId)
 	{
  		if (!HasAuthority())
  		{
  			return;
  		}
  		const TArray<FRTS2DResourceRate>* Column = GetResourceColumn(ColumnIndex);
  		if (!Column)
  		{
  			return;
  		}
  		for (const FRTS2DResourceRate& Entry : *Column)
  		{
  			if (Entry.SharedGroup == GroupId)
  			{
  				ProductionShares.FindOrAdd(RTS2DShareKey(ColumnIndex, GroupId, Entry.Resource)) = 1.f;
  			}
  		}
  		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s production column %d group %d split evenly"), *BuildingDef.DisplayName.ToString(), ColumnIndex, GroupId);
  }

 	void ARTS2DBuilding::TickConstruction(float DeltaSeconds)
 	{
  	const ARTS2DPlayerState* PS = Cast<ARTS2DPlayerState>(UGameplayStatics::GetPlayerState(this, 0));
  	int32 Count = 0;
  	if (UWorld* World = GetWorld())
  	{
  		const float Radius = FMath::Max(50.f, BuildingDef.BuildRadius);
  		for (TActorIterator<ARTS2DUnit> It(World); It; ++It)
  		{
  			const ARTS2DUnit* Unit = *It;
  			if (!IsValid(Unit) || !Unit->IsAlive() || Unit->GetTeam() != ERTS2DTeam::Player || !RTS2DBuildingIsWorker(Unit, PS))
  			{
  				continue;
  			}
  			if (FVector::Dist2D(Unit->GetActorLocation(), GetActorLocation()) <= Radius)
  			{
  				++Count;
  			}
  		}
  	}
  	ActiveBuilders = Count;
  	if (Count < GetRequiredBuilderCount())
  	{
  		return;
  	}
  	const float Total = FMath::Max(0.5f, BuildingDef.BuildSeconds);
  	ConstructionProgress = FMath::Clamp(ConstructionProgress + DeltaSeconds / Total, 0.f, 1.f);
  	if (ConstructionProgress >= 1.f)
  	{
  		bUnderConstruction = false;
  		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: constructed %s"), *BuildingDef.DisplayName.ToString());
  	}
  }

 	bool ARTS2DBuilding::IsResearchQueued(FName ResearchId) const
 	{
  	return ActiveResearchId == ResearchId || ResearchQueue.Contains(ResearchId);
  }

 	float ARTS2DBuilding::GetResearchProgress() const
 	{
  	if (ResearchTotal <= 0.f)
  	{
  		return 0.f;
  	}
  	return FMath::Clamp(1.f - ResearchRemaining / ResearchTotal, 0.f, 1.f);
  }

 	void ARTS2DBuilding::StartNextResearch()
 	{
  	while (ActiveResearchId.IsNone() && ResearchQueue.Num() > 0)
  	{
  		const FName Next = ResearchQueue[0];
  		ResearchQueue.RemoveAt(0);
  		FRTS2DResearchDef ResearchDef;
  		if (!ARTS2DPlayerState::LookupResearch(Next, ResearchDef))
  		{
  			continue;
  		}
  		ActiveResearchId = Next;
  		ResearchTotal = FMath::Max(0.5f, ResearchDef.ResearchSeconds);
  		ResearchRemaining = ResearchTotal;
  		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: research started %s at %s (%.1fs)"), *Next.ToString(), *BuildingDef.DisplayName.ToString(), ResearchTotal);
  	}
  }

 	bool ARTS2DBuilding::StartResearch(FName ResearchId)
 	{
  	if (!HasAuthority() || ResearchId.IsNone())
  	{
  		return false;
  	}
  	ARTS2DPlayerState* PS = Cast<ARTS2DPlayerState>(UGameplayStatics::GetPlayerState(this, 0));
  	FRTS2DResearchDef ResearchDef;
  	if (!PS || !ARTS2DPlayerState::LookupResearch(ResearchId, ResearchDef))
  	{
  		return false;
  	}
  	const FText LockReason = PS->GetResearchLockReason(ResearchId, BuildingId);
  	if (!LockReason.IsEmpty())
  	{
  		UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: research %s refused at %s: %s"), *ResearchId.ToString(), *BuildingId.ToString(), *LockReason.ToString());
  		return false;
  	}
  	if (IsResearchQueued(ResearchId))
  	{
  		UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: research %s already queued at %s"), *ResearchId.ToString(), *BuildingId.ToString());
  		return false;
  	}
  	if (!PS->SpendResources(ResearchDef.Cost))
  	{
  		UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: research %s refused, missing %s"), *ResearchId.ToString(), *ARTS2DPlayerState::FormatCost(ResearchDef.Cost).ToString());
  		return false;
  	}
  	ResearchQueue.Add(ResearchId);
  	if (ActiveResearchId.IsNone())
  	{
  		StartNextResearch();
  	}
  	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: research queued %s at %s (cost %s)"), *ResearchId.ToString(), *BuildingId.ToString(), *ARTS2DPlayerState::FormatCost(ResearchDef.Cost).ToString());
  	return true;
  }

 	bool ARTS2DBuilding::CancelResearch()
 	{
  	if (!HasAuthority() || (ActiveResearchId.IsNone() && ResearchQueue.Num() == 0))
  	{
  		return false;
  	}
  	ResearchQueue.Reset();
  	ActiveResearchId = NAME_None;
  	ResearchRemaining = 0.f;
  	ResearchTotal = 0.f;
  	return true;
  }

 	void ARTS2DBuilding::TickResearch(float DeltaSeconds)
 	{
  	if (ActiveResearchId.IsNone())
  	{
  		StartNextResearch();
  		if (ActiveResearchId.IsNone())
  		{
  			return;
  		}
  	}
  	ResearchRemaining -= DeltaSeconds;
  	if (ResearchRemaining > 0.f)
  	{
  		return;
  	}
  	const FName Finished = ActiveResearchId;
  	ActiveResearchId = NAME_None;
  	ResearchRemaining = 0.f;
  	ResearchTotal = 0.f;
  	if (ARTS2DPlayerState* PS = Cast<ARTS2DPlayerState>(UGameplayStatics::GetPlayerState(this, 0)))
  	{
  		PS->CompleteResearch(Finished);
  	}
  	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: research completed %s at %s"), *Finished.ToString(), *BuildingDef.DisplayName.ToString());
  	StartNextResearch();
  }

  void ARTS2DBuilding::TickRecipes(float DeltaSeconds)
  {
  	ARTS2DPlayerState* PS = Cast<ARTS2DPlayerState>(UGameplayStatics::GetPlayerState(this, 0));
  	if (!PS || BuildingDef.Recipes.IsEmpty() || DeltaSeconds <= 0.f)
  	{
  		return;
  	}

  	bool bAnyMissing = false;
  	FName FirstMissing = NAME_None;
  	for (const FName& RecipeId : BuildingDef.Recipes)
  	{
  		FRTS2DRecipeDef RecipeDef;
  		if (!ARTS2DPlayerState::LookupRecipe(RecipeId, RecipeDef))
  		{
  			continue;
  		}
  		FName Missing = NAME_None;
  		for (const FRTS2DResourceAmount& Input : RecipeDef.Inputs)
  		{
  			if (Input.Amount > 0.f && PS->GetStockpile(Input.Resource) + 0.0001f < Input.Amount)
  			{
  				Missing = Input.Resource;
  				break;
  			}
  		}
  		if (!Missing.IsNone())
  		{
  			bAnyMissing = true;
  			if (FirstMissing.IsNone())
  			{
  				FirstMissing = Missing;
  			}
  			continue;
  		}
  		for (const FRTS2DResourceAmount& Input : RecipeDef.Inputs)
  		{
  			if (Input.Amount > 0.f)
  			{
  				PS->ConsumeResource(Input.Resource, Input.Amount * DeltaSeconds);
  			}
  		}
  		for (const FRTS2DResourceAmount& Output : RecipeDef.Outputs)
  		{
  			if (Output.Amount > 0.f)
  			{
  				PS->AddResource(Output.Resource, Output.Amount * DeltaSeconds);
  			}
  		}
  	}

  	if (bAnyMissing)
  	{
  		if (!bRecipeStarved || RecipeMissingInput != FirstMissing)
  		{
  			bRecipeStarved = true;
  			RecipeMissingInput = FirstMissing;
  			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: %s missing %s, recipe halted"), *BuildingDef.DisplayName.ToString(), *ARTS2DPlayerState::GetResourceDisplayName(FirstMissing).ToString());
  		}
  	}
  	else if (bRecipeStarved)
  	{
  		bRecipeStarved = false;
  		RecipeMissingInput = NAME_None;
  		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s recipes restored"), *BuildingDef.DisplayName.ToString());
  	}
  }

  void ARTS2DBuilding::ApplyPreviewVisuals(float HalfExtent, bool bValid)
  {
  	const FLinearColor Color = bValid ? FLinearColor(1.f, 1.f, 1.f, 0.95f) : FLinearColor(1.f, 0.22f, 0.18f, 0.95f);
  	if (Body)
  	{
  		if (!RTS2DVisuals::ApplyWireframeMaterial(Body, BodyTexture, this, BodySize, Color, false))
  		{
  			SetSpriteTint(Color);
  		}
  	}
  	if (FootprintOutline)
  	{
  		FootprintOutline->SetVisibility(true);
  		const float SizeUU = FMath::Max(100.f, HalfExtent * 2.f);
  		RTS2DVisuals::ApplyWireframeMaterial(FootprintOutline, BodyTexture, this, SizeUU, Color, true);
  		FootprintOutline->SetRelativeLocation(FVector(0.f, 0.f, 3.f));
  	}
  }

  void ARTS2DBuilding::EndPlay(const EEndPlayReason::Type EndPlayReason)
  {
  	Super::EndPlay(EndPlayReason);
		if (BlockedHalfExtent > 0.f)
		{
			if (URTS2DPathGrid* Grid = GetWorld() ? GetWorld()->GetSubsystem<URTS2DPathGrid>() : nullptr)
			{
				Grid->SetBlockedArea(BlockedCenter, BlockedHalfExtent, false);
			}
			BlockedHalfExtent = 0.f;
		}
  }

	void ARTS2DBuilding::BlockFootprint(const FVector& Center, float HalfExtentXY)
	{
		URTS2DPathGrid* Grid = GetWorld() ? GetWorld()->GetSubsystem<URTS2DPathGrid>() : nullptr;
		if (Grid && Grid->IsReady())
		{
			Grid->SetBlockedArea(Center, HalfExtentXY, true);
			BlockedCenter = Center;
			BlockedHalfExtent = HalfExtentXY;
		}
	}

	void ARTS2DBuilding::EnsureFootprintBlocked()
	{
		if (bIsPreview || BlockedHalfExtent > 0.f || BuildingDef.FootprintUU <= 0.f || !GetWorld())
		{
			return;
		}
		for (TActorIterator<ARTS2DBoard> It(GetWorld()); It; ++It)
		{
			ARTS2DBoard* Board = *It;
			if (!Board)
			{
				continue;
			}
			const float Cell = FMath::Max(1.f, Board->CellSize);
			const int32 Size = FMath::Max(1, FMath::RoundToInt(BuildingDef.FootprintUU / Cell));
			const FIntPoint Min = Board->WorldToCell(GetActorLocation()) - FIntPoint(Size / 2, Size / 2);
			const float Half = Size * Cell * 0.5f;
			const FVector Snapped = Board->CellToWorld(Min) + FVector((Size - 1) * Cell * 0.5f, (Size - 1) * Cell * 0.5f, 0.f);
			BlockFootprint(Snapped, Half);
			return;
		}
	}

	void ARTS2DBuilding::SetSpriteTint(const FLinearColor& Tint)
	{
		SpriteTint = Tint;
		if (Body)
		{
			if (UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Body->GetMaterial(0)))
			{
				Instance->SetVectorParameterValue(TEXT("Tint"), Tint);
				return;
			}
		}
		ApplyRosterVisuals();
	}

void ARTS2DBuilding::FinishProduction()
{
	if (Queue.Num() == 0)
	{
		return;
	}

  	TSubclassOf<ARTS2DUnit> UnitClass = Queue[0].UnitClass;
  	const FName ProducedUnitId = Queue[0].UnitId;
	Queue.RemoveAt(0);

	UClass* SpawnClass = UnitClass ? UnitClass.Get() : ARTS2DUnit::StaticClass();
	if (!SpawnClass)
	{
		return;
	}

	const FVector SpawnLocation = GetActorLocation() + FVector(0.f, -220.f, 0.f);
	const FTransform SpawnTransform(FRotator::ZeroRotator, SpawnLocation);
	ARTS2DUnit* Unit = GetWorld()->SpawnActorDeferred<ARTS2DUnit>(SpawnClass, SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Unit)
	{
		UE_LOG(LogRTS2D, Error, TEXT("RTS2D: failed to spawn produced unit"));
		return;
	}

	Unit->Team = Team;
	Unit->UnitId = ProducedUnitId;
	UGameplayStatics::FinishSpawningActor(Unit, SpawnTransform);
	Unit->MoveUnitTo(GetActorLocation() + RallyLocation);
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: production finished, %s (%s) spawned"), *Unit->GetDefRow().ToString(), *ProducedUnitId.ToString());
}

float ARTS2DBuilding::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (!HasAuthority())
	{
		return Applied;
	}

	Health = FMath::Max(0.f, Health - DamageAmount);
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s health %.0f"), *DefRow.ToString(), Health);
	if (Health <= 0.f)
	{
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s destroyed"), *DefRow.ToString());
		Destroy();
	}
	return DamageAmount;
}
