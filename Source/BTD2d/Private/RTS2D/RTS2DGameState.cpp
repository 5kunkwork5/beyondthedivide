#include "RTS2D/RTS2DGameState.h"

#include "Net/UnrealNetwork.h"

ARTS2DGameState::ARTS2DGameState()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ARTS2DGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARTS2DGameState, MatchSeconds);
	DOREPLIFETIME(ARTS2DGameState, PlayerCount);
	DOREPLIFETIME(ARTS2DGameState, EnemyFaction);
}

void ARTS2DGameState::SetEnemyFaction(ERTS2DFaction NewFaction)
{
	if (HasAuthority())
	{
		EnemyFaction = NewFaction;
	}
}

void ARTS2DGameState::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		MatchSeconds += DeltaSeconds;
	}
}
