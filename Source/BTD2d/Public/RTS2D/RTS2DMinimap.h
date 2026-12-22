// Interactive minimap for the RTS HUD: board, obstacles, units, camera frame and mouse input.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Brushes/SlateColorBrush.h"
#include "RTS2DMinimap.generated.h"

class ARTS2DBoard;
class ARTS2DPlayerController;

UCLASS()
class BTD2D_API URTS2DMinimapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URTS2DMinimapWidget(const FObjectInitializer& ObjectInitializer);

	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(EditAnywhere, Category = "Minimap") FLinearColor BoardColor = FLinearColor(0.055f, 0.075f, 0.11f, 1.f);
	UPROPERTY(EditAnywhere, Category = "Minimap") FLinearColor ObstacleColor = FLinearColor(0.16f, 0.18f, 0.24f, 1.f);
	UPROPERTY(EditAnywhere, Category = "Minimap") FLinearColor PlayerColor = FLinearColor(0.25f, 0.85f, 0.4f, 1.f);
	UPROPERTY(EditAnywhere, Category = "Minimap") FLinearColor EnemyColor = FLinearColor(0.9f, 0.25f, 0.25f, 1.f);
	UPROPERTY(EditAnywhere, Category = "Minimap") FLinearColor BuildingColor = FLinearColor(0.35f, 0.7f, 1.f, 1.f);
	UPROPERTY(EditAnywhere, Category = "Minimap") FLinearColor CameraColor = FLinearColor(1.f, 1.f, 1.f, 0.85f);
	UPROPERTY(EditAnywhere, Category = "Minimap") FLinearColor MarqueeColor = FLinearColor(0.3f, 0.9f, 0.5f, 0.35f);

	/** Drag shorter than this many pixels counts as a click. */
	UPROPERTY(EditAnywhere, Category = "Minimap") float DragThreshold = 6.f;

protected:
	FVector2D BoardLocalToWorld(const FGeometry& Geometry, const FVector2D& Local, const ARTS2DBoard& Board) const;
	FVector2D WorldToBoardLocal(const FGeometry& Geometry, const FVector2D& WorldXY, const ARTS2DBoard& Board) const;
	ARTS2DPlayerController* GetRTSController() const;
	ARTS2DBoard* FindBoard() const;

	mutable TSharedPtr<FSlateColorBrush> WhiteBrush;

	bool bDragging = false;
	FVector2D DragStartLocal = FVector2D::ZeroVector;
	FVector2D DragCurrentLocal = FVector2D::ZeroVector;
};
