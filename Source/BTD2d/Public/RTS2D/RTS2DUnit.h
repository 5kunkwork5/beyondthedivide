// A sprite unit that follows a cell path on the XY board. Server-authoritative.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RTS2D/RTS2DTypes.h"
#include "RTS2DUnit.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USphereComponent;
class UTexture2D;
class UDataTable;
class ARTS2DBuilding;

UCLASS()
class BTD2D_API ARTS2DUnit : public AActor
{
	GENERATED_BODY()

public:
	ARTS2DUnit();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit")
	FName DefRow = TEXT("Soldier");

	/** Roster row in DT_RTS2DFactionUnits; empty falls back to the faction's default for DefRow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit")
	FName UnitId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit")
	ERTS2DTeam Team = ERTS2DTeam::Player;

	UPROPERTY(EditDefaultsOnly, Category = "Unit")
	TObjectPtr<UDataTable> DefTable;

	/** How far an attack-move looks for enemies on the way to its goal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit")
	float AggroRadius = 700.f;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> SelectionRing;

	UPROPERTY(EditAnywhere, Category = "Unit")
	TObjectPtr<UTexture2D> BodyTexture;

	UPROPERTY(EditAnywhere, Category = "Unit")
	TObjectPtr<UTexture2D> SelectionTexture;

	/** Sprite width in Unreal units. */
	UPROPERTY(EditAnywhere, Category = "Unit")
	float BodySize = 180.f;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<USphereComponent> PickSphere;

	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "Unit")
	float Health = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Unit")
	float MaxHealth = 100.f;

	/** Blueprint commands. All of them run on the server. */
	UFUNCTION(BlueprintCallable, Category = "Unit")
	void MoveUnitTo(const FVector& Location);

	UFUNCTION(BlueprintCallable, Category = "Unit")
	void OrderAttack(AActor* Target);

	UFUNCTION(BlueprintCallable, Category = "Unit")
	void OrderHarvest(AActor* Node);

	/** Travel to Location, engaging any hostile met inside AggroRadius on the way. */
	UFUNCTION(BlueprintCallable, Category = "Unit")
	void OrderAttackMove(const FVector& Location);

	UFUNCTION(BlueprintCallable, Category = "Unit")
	void UnitSelected();

	UFUNCTION(BlueprintCallable, Category = "Unit")
	void UnitDeselected();

	UFUNCTION(BlueprintCallable, Category = "Unit")
	void StopMovement();

	UFUNCTION(BlueprintPure, Category = "Unit")
	bool IsAlive() const { return Health > 0.f; }

	UFUNCTION(BlueprintPure, Category = "Unit")
	ERTS2DTeam GetTeam() const { return Team; }

	UFUNCTION(BlueprintPure, Category = "Unit")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Unit")
	FName GetDefRow() const { return DefRow; }

	/** The roster row behind this unit, resolved for its faction. */
	UFUNCTION(BlueprintPure, Category = "Unit")
	FName GetUnitId() const { return UnitId; }

	UFUNCTION(BlueprintPure, Category = "Unit")
	bool IsSupportUnit() const { return bSupportUnit; }

	UFUNCTION(BlueprintPure, Category = "Unit")
	FText GetDisplayName() const { return Def.DisplayName; }

	UFUNCTION(BlueprintPure, Category = "Unit")
	ERTS2DOrder GetOrder() const { return Order; }

	/** Applies the faction's doctrine and role label over the unit's base def. */
	UFUNCTION(BlueprintCallable, Category = "Unit")
	void ApplyFactionDoctrine(const FRTS2DFactionDef& FactionDef);

	/** Mends a unit of the same team; used by support-caste units. */
	UFUNCTION(BlueprintCallable, Category = "Unit")
	void Heal(float Amount);

	virtual void Tick(float DeltaSeconds) override;

	static bool LookupDef(const UDataTable* Table, FName Row, FRTS2DUnitDef& OutDef);
	static UDataTable* LoadDefaultDefTable();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION()
	void OnRep_Health();

	FRTS2DUnitDef Def;
	FRTS2DUnitDef BaseDef;
	ERTS2DFaction Faction = ERTS2DFaction::Artifact;
	ERTS2DFaction ResolveFaction() const;
	FName ResolveUnitId() const;
	void ApplyRosterVisuals();
	void MendAllies(float DeltaSeconds);

	FLinearColor SpriteTint = FLinearColor::White;
	bool bSupportUnit = false;
	float MendTimer = 0.f;

	ERTS2DOrder Order = ERTS2DOrder::None;
	FVector GoalLocation = FVector::ZeroVector;
	TArray<FVector> PathPoints;
	int32 PathIndex = 0;

	UPROPERTY()
	TObjectPtr<AActor> OrderTarget;

	UPROPERTY()
	TObjectPtr<AActor> HarvestNode;

	float AttackTimer = 0.f;
	float HarvestTimer = 0.f;
	float RepathTimer = 0.f;
	int32 Carried = 0;
	FName CarriedResource;
	bool bHarvesting = false;
	FVector AttackMoveGoal = FVector::ZeroVector;
	bool bResumeAttackMove = false;

	void ApplyDef();
	void SetSelectedVisual(bool bSelected);
	void FollowPath(float DeltaSeconds);
	bool PathTo(const FVector& Location);
	void TickAttack(float DeltaSeconds);
	void TickAttackMove(float DeltaSeconds);
	void TickHarvest(float DeltaSeconds);
	AActor* FindHostileNear(float Radius) const;
	void DepositCarried();
	void HandleDeath();
	ARTS2DBuilding* FindNearestDropOff() const;
};
