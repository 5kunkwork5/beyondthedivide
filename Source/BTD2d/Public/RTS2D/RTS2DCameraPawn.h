// Orthographic camera pawn that looks straight down at the XY board.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "RTS2DCameraPawn.generated.h"

class UCameraComponent;
class USceneComponent;
class ARTS2DBoard;

UCLASS()
class BTD2D_API ARTS2DCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ARTS2DCameraPawn();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MinOrthoWidth = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MaxOrthoWidth = 8000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float DefaultOrthoWidth = 4000.f;

	/** World units per second at the default zoom. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float PanSpeed = 2200.f;

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void PanLocal(const FVector2D& Pan, float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void AddZoom(float Delta);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ResetView();

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void FocusOn(const FVector& WorldLocation);

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetOrthoWidth() const;

	virtual void BeginPlay() override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USceneComponent> Root;

	FVector HomeLocation = FVector::ZeroVector;

	ARTS2DBoard* FindBoard() const;
	void ClampToBoard();
};
