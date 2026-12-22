#include "RTS2D/RTS2DMinimap.h"

#include "EngineUtils.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "RTS2D/RTS2DBoard.h"
#include "RTS2D/RTS2DBuilding.h"
#include "RTS2D/RTS2DCameraPawn.h"
#include "RTS2D/RTS2DLog.h"
#include "RTS2D/RTS2DPlayerController.h"
#include "RTS2D/RTS2DUnit.h"

URTS2DMinimapWidget::URTS2DMinimapWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	WhiteBrush = MakeShared<FSlateColorBrush>(FLinearColor::White);
}

ARTS2DPlayerController* URTS2DMinimapWidget::GetRTSController() const
{
	return Cast<ARTS2DPlayerController>(GetOwningPlayer());
}

ARTS2DBoard* URTS2DMinimapWidget::FindBoard() const
{
	if (const UWorld* World = GetWorld())
	{
		for (TActorIterator<ARTS2DBoard> It(const_cast<UWorld*>(World)); It; ++It)
		{
			return *It;
		}
	}
	return nullptr;
}

FVector2D URTS2DMinimapWidget::WorldToBoardLocal(const FGeometry& Geometry, const FVector2D& WorldXY, const ARTS2DBoard& Board) const
{
	const FVector2D Half = Board.GetHalfExtentXY();
	const FVector Origin = Board.GetActorLocation();
	const FVector2D Size = FVector2D(Geometry.GetLocalSize());

	const float U = FMath::Clamp((WorldXY.X - Origin.X + Half.X) / FMath::Max(1.f, 2.f * Half.X), 0.f, 1.f);
	const float V = FMath::Clamp((WorldXY.Y - Origin.Y + Half.Y) / FMath::Max(1.f, 2.f * Half.Y), 0.f, 1.f);
	return FVector2D(U * Size.X, (1.f - V) * Size.Y);
}

FVector2D URTS2DMinimapWidget::BoardLocalToWorld(const FGeometry& Geometry, const FVector2D& Local, const ARTS2DBoard& Board) const
{
	const FVector2D Half = Board.GetHalfExtentXY();
	const FVector Origin = Board.GetActorLocation();
	const FVector2D Size = FVector2D(Geometry.GetLocalSize());

	const float U = FMath::Clamp(Local.X / FMath::Max(1.f, Size.X), 0.f, 1.f);
	const float V = FMath::Clamp(1.f - Local.Y / FMath::Max(1.f, Size.Y), 0.f, 1.f);
	return FVector2D(Origin.X - Half.X + U * 2.f * Half.X, Origin.Y - Half.Y + V * 2.f * Half.Y);
}

int32 URTS2DMinimapWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	int32 Layer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	const FVector2D Size = FVector2D(AllottedGeometry.GetLocalSize());
	if (Size.X <= 1.f || Size.Y <= 1.f)
	{
		return Layer;
	}

	auto Box = [&](const FVector2D& Position, const FVector2D& BoxSize, const FLinearColor& Color, int32& InOutLayer)
	{
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			++InOutLayer,
			AllottedGeometry.ToPaintGeometry(BoxSize, FSlateLayoutTransform(Position)),
			WhiteBrush.Get(),
			ESlateDrawEffect::None,
			Color);
	};

	Box(FVector2D::ZeroVector, Size, BoardColor, Layer);

	const ARTS2DBoard* Board = FindBoard();
	if (!Board)
	{
		return Layer;
	}

	const float CellPx = (Board->CellSize / FMath::Max(1.f, 2.f * Board->GetHalfExtentXY().X)) * Size.X;
	for (const FIntPoint& Cell : Board->ObstacleCells)
	{
		const FVector World = Board->CellToWorld(Cell);
		const FVector2D Local = WorldToBoardLocal(AllottedGeometry, FVector2D(World.X, World.Y), *Board);
		Box(Local - FVector2D(CellPx * 0.5f, CellPx * 0.5f), FVector2D(CellPx, CellPx), ObstacleColor, Layer);
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ARTS2DUnit> It(World); It; ++It)
		{
			const ARTS2DUnit* Unit = *It;
			if (!IsValid(Unit))
			{
				continue;
			}
			const FVector Location = Unit->GetActorLocation();
			const FVector2D Local = WorldToBoardLocal(AllottedGeometry, FVector2D(Location.X, Location.Y), *Board);
			const float Dot = Unit->GetTeam() == ERTS2DTeam::Player ? 5.f : 4.f;
			Box(Local - FVector2D(Dot * 0.5f, Dot * 0.5f), FVector2D(Dot, Dot), Unit->GetTeam() == ERTS2DTeam::Player ? PlayerColor : EnemyColor, Layer);
		}

		for (TActorIterator<ARTS2DBuilding> It(World); It; ++It)
		{
			const ARTS2DBuilding* Building = *It;
			if (!IsValid(Building))
			{
				continue;
			}
			const FVector Location = Building->GetActorLocation();
			const FVector2D Local = WorldToBoardLocal(AllottedGeometry, FVector2D(Location.X, Location.Y), *Board);
			const float Dot = 7.f;
			const FLinearColor Color = Building->GetTeam() == ERTS2DTeam::Player ? BuildingColor : EnemyColor;
			Box(Local - FVector2D(Dot * 0.5f, Dot * 0.5f), FVector2D(Dot, Dot), Color, Layer);
		}
	}

	// Camera frustum footprint on the board.
	if (const ARTS2DPlayerController* PC = GetRTSController())
	{
		if (const APawn* Pawn = PC->GetPawn())
		{
			const ARTS2DCameraPawn* Camera = Cast<ARTS2DCameraPawn>(Pawn);
			const float OrthoWidth = Camera ? Camera->GetOrthoWidth() : 4000.f;
			int32 ViewX = 0;
			int32 ViewY = 0;
			PC->GetViewportSize(ViewX, ViewY);
			const float Aspect = (ViewX > 0 && ViewY > 0) ? static_cast<float>(ViewX) / static_cast<float>(ViewY) : 1.7778f;

			const FVector Center = Pawn->GetActorLocation();
			const FVector2D HalfView(OrthoWidth * 0.5f * Aspect, OrthoWidth * 0.5f);
			const FVector2D Min = WorldToBoardLocal(AllottedGeometry, FVector2D(Center.X - HalfView.X, Center.Y - HalfView.Y), *Board);
			const FVector2D Max = WorldToBoardLocal(AllottedGeometry, FVector2D(Center.X + HalfView.X, Center.Y + HalfView.Y), *Board);

			TArray<FVector2D> Points;
			Points.Add(FVector2D(Min.X, Min.Y));
			Points.Add(FVector2D(Max.X, Min.Y));
			Points.Add(FVector2D(Max.X, Max.Y));
			Points.Add(FVector2D(Min.X, Max.Y));
			Points.Add(FVector2D(Min.X, Min.Y));
			FSlateDrawElement::MakeLines(OutDrawElements, ++Layer, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, CameraColor, true, 1.5f);
		}
	}

	if (bDragging)
	{
		const FVector2D Min(FMath::Min(DragStartLocal.X, DragCurrentLocal.X), FMath::Min(DragStartLocal.Y, DragCurrentLocal.Y));
		const FVector2D Max(FMath::Max(DragStartLocal.X, DragCurrentLocal.X), FMath::Max(DragStartLocal.Y, DragCurrentLocal.Y));
		Box(Min, Max - Min, MarqueeColor, Layer);
	}

	return Layer;
}

FReply URTS2DMinimapWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	ARTS2DPlayerController* PC = GetRTSController();
	ARTS2DBoard* Board = FindBoard();
	if (!PC || !Board)
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	const FVector2D Local = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDragging = true;
		DragStartLocal = Local;
		DragCurrentLocal = Local;
		return FReply::Handled().CaptureMouse(TakeWidget());
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		const FVector2D World = BoardLocalToWorld(InGeometry, Local, *Board);
		PC->IssueAttackMoveToWorld(FVector(World.X, World.Y, 0.f));
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: minimap attack-move to (%.0f, %.0f)"), World.X, World.Y);
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

FReply URTS2DMinimapWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDragging)
	{
		DragCurrentLocal = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply URTS2DMinimapWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bDragging || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	}

	bDragging = false;
	DragCurrentLocal = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

	ARTS2DPlayerController* PC = GetRTSController();
	ARTS2DBoard* Board = FindBoard();
	if (!PC || !Board)
	{
		return FReply::Handled();
	}

	const FVector2D Delta = DragCurrentLocal - DragStartLocal;
	if (Delta.Size() < DragThreshold)
	{
		const FVector2D World = BoardLocalToWorld(InGeometry, DragStartLocal, *Board);
		PC->FocusBoardPoint(World);
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: minimap camera to (%.0f, %.0f)"), World.X, World.Y);
	}
	else
	{
		const FVector2D WorldA = BoardLocalToWorld(InGeometry, DragStartLocal, *Board);
		const FVector2D WorldB = BoardLocalToWorld(InGeometry, DragCurrentLocal, *Board);
		const FVector2D Min(FMath::Min(WorldA.X, WorldB.X), FMath::Min(WorldA.Y, WorldB.Y));
		const FVector2D Max(FMath::Max(WorldA.X, WorldB.X), FMath::Max(WorldA.Y, WorldB.Y));
		const bool bAdditive = InMouseEvent.IsShiftDown();
		PC->SelectInWorldRect(Min, Max, bAdditive);
	}

	return FReply::Handled().ReleaseMouseCapture();
}
