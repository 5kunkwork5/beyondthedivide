#include "RTS2D/RTS2DUnit.h"

#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/DataTable.h"
#include "EngineUtils.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "RTS2D/RTS2DBuilding.h"
#include "RTS2D/RTS2DGameState.h"
#include "RTS2D/RTS2DLog.h"
#include "RTS2D/RTS2DPathGrid.h"
#include "RTS2D/RTS2DPlayerState.h"
#include "RTS2D/RTS2DResourceNode.h"
#include "RTS2D/RTS2DVisuals.h"

ARTS2DUnit::ARTS2DUnit()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetRelativeLocation(FVector(0.f, 0.f, 6.f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetGenerateOverlapEvents(false);
	Body->SetCastShadow(false);

	SelectionRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SelectionRing"));
	SelectionRing->SetupAttachment(Root);
	SelectionRing->SetRelativeLocation(FVector(0.f, 0.f, 3.f));
	SelectionRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SelectionRing->SetGenerateOverlapEvents(false);
	SelectionRing->SetCastShadow(false);
	SelectionRing->SetHiddenInGame(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneMesh.Succeeded())
	{
		Body->SetStaticMesh(PlaneMesh.Object);
		SelectionRing->SetStaticMesh(PlaneMesh.Object);
	}

	PickSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickSphere"));
	PickSphere->SetupAttachment(Root);
	PickSphere->InitSphereRadius(90.f);
	PickSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickSphere->SetCollisionObjectType(ECC_Pawn);
	PickSphere->SetCollisionResponseToAllChannels(ECR_Block);
	PickSphere->SetGenerateOverlapEvents(false);

	bReplicates = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(20.f);
	SetCanBeDamaged(true);
}

void ARTS2DUnit::BeginPlay()
{
	Super::BeginPlay();
	ApplyDef();
	BaseDef = Def;
	Faction = ResolveFaction();

	FRTS2DFactionDef FactionDef;
	if (ARTS2DPlayerState::LookupFactionDef(Faction, FactionDef))
	{
		ApplyFactionDoctrine(FactionDef);
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s wears %s doctrine (hp %.0f, dmg %.0f, speed %.0f)"),
			*DefRow.ToString(), *ARTS2DPlayerState::GetFactionRowName(Faction).ToString(), MaxHealth, Def.Damage, Def.Speed);
	}

	SetSelectedVisual(false);

	ApplyRosterVisuals();
	RTS2DVisuals::ApplySprite(SelectionRing, SelectionTexture, this, BodySize * 1.35f);
}

UDataTable* ARTS2DUnit::LoadDefaultDefTable()
{
	return LoadObject<UDataTable>(nullptr, TEXT("/Game/RTS2D/Data/DT_RTS2DUnits.DT_RTS2DUnits"));
}

bool ARTS2DUnit::LookupDef(const UDataTable* Table, FName Row, FRTS2DUnitDef& OutDef)
{
	if (!Table || Row.IsNone())
	{
		return false;
	}

	if (const FRTS2DUnitDef* Found = Table->FindRow<FRTS2DUnitDef>(Row, TEXT("RTS2D"), false))
	{
		OutDef = *Found;
		return true;
	}
	return false;
}

void ARTS2DUnit::ApplyDef()
{
	UDataTable* Table = DefTable ? DefTable.Get() : LoadDefaultDefTable();
	if (Table && LookupDef(Table, DefRow, Def))
	{
		MaxHealth = FMath::Max(1.f, Def.MaxHealth);
		Health = MaxHealth;
		PickSphere->SetSphereRadius(FMath::Max(60.f, Def.AttackRange * 0.35f));
	}

	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s ready (hp %.0f, speed %.0f, team %d)"),
		*DefRow.ToString(), MaxHealth, Def.Speed, static_cast<int32>(Team));
}

ERTS2DFaction ARTS2DUnit::ResolveFaction() const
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

	FName ARTS2DUnit::ResolveUnitId() const
	{
		if (!UnitId.IsNone())
		{
		FRTS2DFactionUnitDef Validated;
		if (ARTS2DPlayerState::LookupFactionUnit(Faction, UnitId, Validated))
		{
			return UnitId;
		}
		}
		return ARTS2DPlayerState::GetDefaultUnitForRole(Faction, DefRow);
	}

	void ARTS2DUnit::ApplyRosterVisuals()
	{
		RTS2DVisuals::ApplySprite(Body, BodyTexture, this, BodySize, SpriteTint);
	}

void ARTS2DUnit::ApplyFactionDoctrine(const FRTS2DFactionDef& FactionDef)
{
	const float OldMaxHealth = FMath::Max(1.f, MaxHealth);
	const float HealthRatio = FMath::Clamp(Health / OldMaxHealth, 0.f, 1.f);
		Faction = ResolveFaction();

	Def = BaseDef;
	Def.MaxHealth = FMath::Max(1.f, BaseDef.MaxHealth * FMath::Max(0.1f, FactionDef.HealthMultiplier));
	Def.Damage = FMath::Max(0.f, BaseDef.Damage * FMath::Max(0.f, FactionDef.DamageMultiplier));
	Def.Speed = FMath::Max(10.f, BaseDef.Speed * FMath::Max(0.1f, FactionDef.SpeedMultiplier));
	Def.HarvestAmount = FMath::Max(1, FMath::RoundToInt(BaseDef.HarvestAmount * FMath::Max(0.1f, FactionDef.HarvestMultiplier)));

	const FText RoleLabel = ARTS2DPlayerState::GetRoleLabel(FactionDef, DefRow);
	if (!RoleLabel.IsEmpty())
	{
		Def.DisplayName = RoleLabel;
	}

		bSupportUnit = false;
		const FName RosterId = ResolveUnitId();
		FRTS2DFactionUnitDef RosterDef;
		if (!RosterId.IsNone() && ARTS2DPlayerState::LookupFactionUnit(Faction, RosterId, RosterDef))
		{
			UnitId = RosterId;
			Def = BaseDef;
			Def.DisplayName = RosterDef.DisplayName;
			Def.MaxHealth = FMath::Max(1.f, RosterDef.MaxHealth);
			Def.Speed = FMath::Max(10.f, RosterDef.Speed);
			Def.Damage = FMath::Max(0.f, RosterDef.Damage);
			Def.AttackRange = FMath::Max(0.f, RosterDef.AttackRange);
			Def.AttackInterval = FMath::Max(0.2f, RosterDef.AttackInterval);
			Def.Cost = RosterDef.Cost;
			Def.SupplyCost = FMath::Max(0, RosterDef.SupplyCost);
			Def.BuildSeconds = FMath::Max(0.5f, RosterDef.TrainSeconds);
			Def.HarvestAmount = FMath::Max(1, RosterDef.HarvestAmount);
			Def.HarvestSeconds = FMath::Max(0.5f, RosterDef.HarvestSeconds);
			Def.bIsWorker = RosterDef.bIsWorker;
			bSupportUnit = RosterDef.bIsSupport;
			BodySize = RosterDef.BodySize;
			SpriteTint = RosterDef.Tint;
			if (UTexture2D* Sprite = RosterDef.Sprite.LoadSynchronous())
			{
				BodyTexture = Sprite;
			}
			PickSphere->SetSphereRadius(FMath::Max(60.f, Def.AttackRange * 0.35f));
			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s uses roster row %s (%s, hp %.0f, dmg %.0f)"),
				*DefRow.ToString(), *RosterId.ToString(), *RosterDef.DisplayName.ToString(), Def.MaxHealth, Def.Damage);
		}
		else
		{
			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s has no roster row for %s, using base def"),
				*DefRow.ToString(), *ARTS2DPlayerState::GetFactionRowName(Faction).ToString());
		}

	MaxHealth = Def.MaxHealth;
	Health = FMath::Clamp(MaxHealth * (HealthRatio <= 0.f ? 1.f : HealthRatio), 1.f, MaxHealth);
		ApplyRosterVisuals();
}

	void ARTS2DUnit::Heal(float Amount)
	{
		if (!HasAuthority() || !IsAlive() || Amount <= 0.f)
		{
			return;
		}
		const float Before = Health;
		Health = FMath::Clamp(Health + Amount, 0.f, MaxHealth);
		if (Health > Before)
		{
			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s mended to %.0f"), *DefRow.ToString(), Health);
		}
	}

	void ARTS2DUnit::MendAllies(float DeltaSeconds)
	{
		if (!bSupportUnit || !IsAlive())
		{
			return;
		}

		MendTimer -= DeltaSeconds;
		if (MendTimer > 0.f)
		{
			return;
		}
		MendTimer = FMath::Max(0.5f, Def.AttackInterval);

		ARTS2DUnit* Best = nullptr;
		float BestMissing = 0.f;
		const float Range = FMath::Max(200.f, Def.AttackRange);
		for (TActorIterator<ARTS2DUnit> It(GetWorld()); It; ++It)
		{
			ARTS2DUnit* Candidate = *It;
			if (!IsValid(Candidate) || Candidate->GetTeam() != Team || !Candidate->IsAlive())
			{
				continue;
			}
			const float Missing = Candidate->MaxHealth - Candidate->GetHealth();
			if (Missing <= 0.f)
			{
				continue;
			}
			if (FVector::Dist2D(GetActorLocation(), Candidate->GetActorLocation()) > Range)
			{
				continue;
			}
			if (Missing > BestMissing)
			{
				BestMissing = Missing;
				Best = Candidate;
			}
		}

		if (Best)
		{
			Best->Heal(FMath::Max(1.f, Def.Damage));
		}
	}

void ARTS2DUnit::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARTS2DUnit, Health);
}

void ARTS2DUnit::OnRep_Health()
{
}

void ARTS2DUnit::SetSelectedVisual(bool bSelected)
{
	if (SelectionRing)
	{
		SelectionRing->SetHiddenInGame(!bSelected);
	}
}

void ARTS2DUnit::UnitSelected()
{
	SetSelectedVisual(true);
}

void ARTS2DUnit::UnitDeselected()
{
	SetSelectedVisual(false);
}

bool ARTS2DUnit::PathTo(const FVector& Location)
{
	PathPoints.Reset();
	PathIndex = 0;
	GoalLocation = Location;

	URTS2DPathGrid* Grid = GetWorld() ? GetWorld()->GetSubsystem<URTS2DPathGrid>() : nullptr;
	if (!Grid || !Grid->FindPath(GetActorLocation(), Location, PathPoints))
	{
		PathPoints.Reset();
		PathPoints.Add(FVector(Location.X, Location.Y, 0.f));
	}
	return PathPoints.Num() > 0;
}

void ARTS2DUnit::MoveUnitTo(const FVector& Location)
{
	if (!HasAuthority())
	{
		return;
	}

	Order = ERTS2DOrder::Move;
	OrderTarget = nullptr;
	HarvestNode = nullptr;
	bHarvesting = false;
	bResumeAttackMove = false;
	PathTo(Location);
}

void ARTS2DUnit::OrderAttack(AActor* Target)
{
	if (!HasAuthority() || !IsValid(Target))
	{
		return;
	}

	Order = ERTS2DOrder::Attack;
	OrderTarget = Target;
	AttackTimer = 0.f;
	RepathTimer = 0.f;
	PathTo(Target->GetActorLocation());
}

void ARTS2DUnit::OrderAttackMove(const FVector& Location)
{
	if (!HasAuthority())
	{
		return;
	}

	Order = ERTS2DOrder::AttackMove;
	OrderTarget = nullptr;
	HarvestNode = nullptr;
	bHarvesting = false;
	bResumeAttackMove = false;
	AttackMoveGoal = Location;
	PathTo(Location);
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s attack-move to (%.0f, %.0f)"), *DefRow.ToString(), Location.X, Location.Y);
}

void ARTS2DUnit::OrderHarvest(AActor* Node)
{
	if (!HasAuthority() || !IsValid(Node) || !Def.bIsWorker)
	{
		UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: %s cannot harvest"), *DefRow.ToString());
		return;
	}

	Order = ERTS2DOrder::Harvest;
	HarvestNode = Node;
	bHarvesting = false;
	bResumeAttackMove = false;
	HarvestTimer = Def.HarvestSeconds;
	PathTo(Node->GetActorLocation());
}

void ARTS2DUnit::StopMovement()
{
	if (!HasAuthority())
	{
		return;
	}
	Order = ERTS2DOrder::None;
	PathPoints.Reset();
	PathIndex = 0;
	AttackTimer = 0.f;
	bResumeAttackMove = false;
}

void ARTS2DUnit::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority() || !IsAlive())
	{
		return;
	}

	MendAllies(DeltaSeconds);

	switch (Order)
	{
	case ERTS2DOrder::Move:
		FollowPath(DeltaSeconds);
		break;
	case ERTS2DOrder::Attack:
		TickAttack(DeltaSeconds);
		break;
	case ERTS2DOrder::Harvest:
		TickHarvest(DeltaSeconds);
		break;
	case ERTS2DOrder::AttackMove:
		TickAttackMove(DeltaSeconds);
		break;
	default:
		break;
	}
}

void ARTS2DUnit::TickAttackMove(float DeltaSeconds)
{
	if (AActor* Hostile = FindHostileNear(AggroRadius))
	{
		bResumeAttackMove = true;
		Order = ERTS2DOrder::Attack;
		OrderTarget = Hostile;
		AttackTimer = 0.f;
		RepathTimer = 0.f;
		PathTo(Hostile->GetActorLocation());
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s engaging %s on attack-move"), *DefRow.ToString(), *Hostile->GetName());
		return;
	}

	FollowPath(DeltaSeconds);
	if (!PathPoints.IsValidIndex(PathIndex))
	{
		Order = ERTS2DOrder::None;
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s attack-move complete"), *DefRow.ToString());
	}
}

AActor* ARTS2DUnit::FindHostileNear(float Radius) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	AActor* Best = nullptr;
	float BestDistance = Radius;

	for (TActorIterator<ARTS2DUnit> It(World); It; ++It)
	{
		ARTS2DUnit* Candidate = *It;
		if (!IsValid(Candidate) || Candidate == this || !Candidate->IsAlive() || Candidate->GetTeam() == Team)
		{
			continue;
		}
		const float Distance = FVector::Dist2D(GetActorLocation(), Candidate->GetActorLocation());
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Candidate;
		}
	}

	for (TActorIterator<ARTS2DBuilding> It(World); It; ++It)
	{
		ARTS2DBuilding* Candidate = *It;
		if (!IsValid(Candidate) || Candidate->GetTeam() == Team)
		{
			continue;
		}
		const float Distance = FVector::Dist2D(GetActorLocation(), Candidate->GetActorLocation());
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Candidate;
		}
	}

	return Best;
}

void ARTS2DUnit::FollowPath(float DeltaSeconds)
{
	if (!PathPoints.IsValidIndex(PathIndex))
	{
		return;
	}

	const FVector Current = GetActorLocation();
	const FVector Next = PathPoints[PathIndex];
	FVector2D To = FVector2D(Next.X - Current.X, Next.Y - Current.Y);
	const float Distance = To.Size();
	const float Step = FMath::Max(1.f, Def.Speed) * DeltaSeconds;

	if (Distance <= Step)
	{
		SetActorLocation(FVector(Next.X, Next.Y, Current.Z));
		++PathIndex;
		if (!PathPoints.IsValidIndex(PathIndex))
		{
			if (Order == ERTS2DOrder::Move)
			{
				Order = ERTS2DOrder::None;
				UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s arrived"), *DefRow.ToString());
			}
		}
		return;
	}

	To /= Distance;
	SetActorLocation(FVector(Current.X + To.X * Step, Current.Y + To.Y * Step, Current.Z));
}

void ARTS2DUnit::TickAttack(float DeltaSeconds)
{
	AActor* Target = OrderTarget.Get();
	if (!IsValid(Target))
	{
		if (bResumeAttackMove)
		{
			bResumeAttackMove = false;
			Order = ERTS2DOrder::AttackMove;
			PathTo(AttackMoveGoal);
			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s resumes attack-move"), *DefRow.ToString());
		}
		else
		{
			Order = ERTS2DOrder::None;
		}
		return;
	}

	const float Range = FMath::Max(60.f, Def.AttackRange);
	const float Distance = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation());

	if (Distance > Range)
	{
		RepathTimer -= DeltaSeconds;
		if (RepathTimer <= 0.f || !PathPoints.IsValidIndex(PathIndex))
		{
			RepathTimer = 0.5f;
			PathTo(Target->GetActorLocation());
		}
		FollowPath(DeltaSeconds);
		return;
	}

	PathPoints.Reset();
	PathIndex = 0;
	AttackTimer -= DeltaSeconds;
	if (AttackTimer <= 0.f)
	{
		AttackTimer = FMath::Max(0.2f, Def.AttackInterval);
		UGameplayStatics::ApplyDamage(Target, FMath::Max(1.f, Def.Damage), GetInstigatorController(), this, UDamageType::StaticClass());
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s hits %s for %.0f"), *DefRow.ToString(), *Target->GetName(), Def.Damage);
	}
}

void ARTS2DUnit::TickHarvest(float DeltaSeconds)
{
	ARTS2DResourceNode* Node = Cast<ARTS2DResourceNode>(HarvestNode.Get());
	if (!IsValid(Node) || Node->IsDepleted())
	{
		Order = ERTS2DOrder::None;
		HarvestNode = nullptr;
		return;
	}

	if (!bHarvesting && Carried <= 0)
	{
		const float Distance = FVector::Dist2D(GetActorLocation(), Node->GetActorLocation());
		if (Distance > 150.f)
		{
			if (!PathPoints.IsValidIndex(PathIndex))
			{
				PathTo(Node->GetActorLocation());
			}
			FollowPath(DeltaSeconds);
			return;
		}

		HarvestTimer -= DeltaSeconds;
		if (HarvestTimer <= 0.f)
		{
			CarriedResource = Node->GetResource();
			Carried = Node->Extract(FMath::Max(1, Def.HarvestAmount));
			bHarvesting = false;
			HarvestTimer = Def.HarvestSeconds;
			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: harvest %d %s carried"), Carried, *CarriedResource.ToString());

			if (ARTS2DBuilding* DropOff = FindNearestDropOff())
			{
				PathTo(DropOff->GetActorLocation() + FVector(0.f, -160.f, 0.f));
			}
			else
			{
				DepositCarried();
			}
		}
		return;
	}

	if (Carried > 0)
	{
		if (PathPoints.IsValidIndex(PathIndex))
		{
			FollowPath(DeltaSeconds);
			return;
		}
		DepositCarried();
	}
}

void ARTS2DUnit::DepositCarried()
{
	if (Carried <= 0)
	{
		return;
	}

	if (ARTS2DPlayerState* PS = Cast<ARTS2DPlayerState>(UGameplayStatics::GetPlayerState(this, 0)))
	{
		PS->AddResource(CarriedResource, static_cast<float>(Carried));
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: deposit %d %s (total %.1f)"), Carried, *CarriedResource.ToString(), PS->GetStockpile(CarriedResource));
	}
	Carried = 0;
	CarriedResource = NAME_None;

	if (ARTS2DResourceNode* Node = Cast<ARTS2DResourceNode>(HarvestNode.Get()))
	{
		if (!Node->IsDepleted())
		{
			PathTo(Node->GetActorLocation());
			HarvestTimer = Def.HarvestSeconds;
			return;
		}
	}
	Order = ERTS2DOrder::None;
}

ARTS2DBuilding* ARTS2DUnit::FindNearestDropOff() const
{
	ARTS2DBuilding* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (TActorIterator<ARTS2DBuilding> It(GetWorld()); It; ++It)
	{
		ARTS2DBuilding* Candidate = *It;
		if (!Candidate->IsDropOff() || Candidate->GetTeam() != Team)
		{
			continue;
		}
		const float Distance = FVector::Dist2D(GetActorLocation(), Candidate->GetActorLocation());
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Candidate;
		}
	}
	return Best;
}

float ARTS2DUnit::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (!HasAuthority() || !IsAlive())
	{
		return Applied;
	}

	Health = FMath::Max(0.f, Health - DamageAmount);
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s health %.0f"), *DefRow.ToString(), Health);
	if (Health <= 0.f)
	{
		HandleDeath();
	}
	return DamageAmount;
}

void ARTS2DUnit::HandleDeath()
{
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: %s died"), *DefRow.ToString());
	Destroy();
}
