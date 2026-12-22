#include "RTS2D/RTS2DGameMode.h"

#include "RTS2D/RTS2DCameraPawn.h"
#include "RTS2D/RTS2DGameState.h"
#include "RTS2D/RTS2DHUD.h"
#include "RTS2D/RTS2DPlayerController.h"
#include "RTS2D/RTS2DPlayerState.h"

ARTS2DGameMode::ARTS2DGameMode()
{
	DefaultPawnClass = ARTS2DCameraPawn::StaticClass();
	PlayerControllerClass = ARTS2DPlayerController::StaticClass();
	HUDClass = ARTS2DHUD::StaticClass();
	GameStateClass = ARTS2DGameState::StaticClass();
	PlayerStateClass = ARTS2DPlayerState::StaticClass();
}
