// Defaults the template needs: camera pawn, RTS controller, HUD and replicated state.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RTS2DGameMode.generated.h"

UCLASS()
class BTD2D_API ARTS2DGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARTS2DGameMode();
};
