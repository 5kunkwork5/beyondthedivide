// Match-level state shared by every player.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "RTS2D/RTS2DTypes.h"
#include "RTS2DGameState.generated.h"

UCLASS()
class BTD2D_API ARTS2DGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ARTS2DGameState();

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	float MatchSeconds = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	int32 PlayerCount = 1;

	/** Identity the placed Enemy-team units wear; the rival of the player's chosen faction. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Faction")
	ERTS2DFaction EnemyFaction = ERTS2DFaction::Sydonian;

	UFUNCTION(BlueprintCallable, Category = "Faction")
	void SetEnemyFaction(ERTS2DFaction NewFaction);

	UFUNCTION(BlueprintPure, Category = "Faction")
	ERTS2DFaction GetEnemyFaction() const { return EnemyFaction; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
